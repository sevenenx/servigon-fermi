#!/usr/bin/env python3
"""Gate R1: Build & verify minimal Ring-0 fermi_bridge.ko, UAPI ABI & helper scripts (0 sudo)."""
import os
import platform
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KMOD = os.path.join(ROOT, "kmod")
KO = os.path.join(ROOT, "dist", "fermi_bridge.ko")
sys.path.insert(0, os.path.join(ROOT, "tools"))
from fermi_build_util import run_loc4
from pathlib import Path

ABI_PROBE_C = r"""
#include <stdio.h>
#include <stddef.h>
#include "fermi_bridge_abi.h"
int main(void) {
    if (FERMI_BRIDGE_ABI_VER != 0x00060100U) return 1;
    if (FERMI_BRIDGE_MAX_GTT != (512ULL << 20)) return 2;
    if (sizeof(struct fermi_bridge_info) != 88) return 3;
    if (sizeof(struct fermi_dma_alloc) != 40) return 4;
    if (sizeof(struct fermi_dma_pages) != 24) return 5;
    if (sizeof(struct fermi_dma_free) != 8) return 6;
    if (sizeof(struct fermi_dma_export) != 16) return 7;
    if (sizeof(struct fermi_irq_ctl) != 8) return 8;
    if (sizeof(struct fermi_irq_wait) != 24) return 9;
    if (sizeof(struct fermi_pramin_op) != 24) return 10;
    if (sizeof(struct fermi_pm_ctl) != 24 || (unsigned long)FERMI_IOC_PM_CTL != 0xC0184609UL) return 11;
    if (sizeof(struct fermi_submit_req) != 56 || (unsigned long)FERMI_IOC_SUBMIT != 0xC038460AUL) return 12;
    if (sizeof(struct fermi_userptr_dma) != 40 || (unsigned long)FERMI_IOC_USERPTR_DMA != 0xC028460BUL) return 13;
    if (sizeof(struct fermi_fence_wait) != 24 || (unsigned long)FERMI_IOC_FENCE_WAIT != 0xC018460CUL) return 14;
    if (sizeof(struct fermi_vram_alloc) != 32 || (unsigned long)FERMI_IOC_VRAM_ALLOC != 0xC020460DUL) return 15;
    if (sizeof(struct fermi_vram_free) != 16 || (unsigned long)FERMI_IOC_VRAM_FREE != 0x4010460EUL) return 16;
    if (sizeof(struct fermi_gpu_stat) != 96 || (unsigned long)FERMI_IOC_GPU_STAT != 0x8060460FUL) return 17;
    if ((unsigned long)DRM_IOCTL_FERMI_SUBMIT != 0xC0386441UL) return 18;
    if ((unsigned long)DRM_IOCTL_FERMI_GPU_STAT != 0x80606446UL) return 19;
    if (sizeof(struct fermi_telem_v1) != 88 || (unsigned long)FERMI_IOC_TELEM_V1 != 0x80584610UL) return 20;
    if ((unsigned long)DRM_IOCTL_FERMI_TELEM_V1 != 0x80586447UL) return 21;
    printf("ABI_OK v6.1(16+8 ioctls) info=%zu submit=%zu uptr=%zu stat=%zu telem=%zu\n",
           sizeof(struct fermi_bridge_info), sizeof(struct fermi_submit_req),
           sizeof(struct fermi_userptr_dma), sizeof(struct fermi_gpu_stat),
           sizeof(struct fermi_telem_v1));
    return 0;
}
"""


def run(cmd, cwd=ROOT):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"CMD FAILED ({r.returncode}): {cmd}\n{r.stdout}\n{r.stderr}")
    return r.stdout


def check_fasm2_ring0_abi():
    """Guard against [rbp-N] saved-reg clobbers, stack underflow & u16 DRM timing over-reads."""
    u16_dm = re.compile(r"\bOFF_DM_(HDISP|VDISP|HTOT|VTOT|HSS|HSE|HBE|VSS|VSE|VBE)\b")
    for fn in sorted(os.listdir(KMOD)):
        if not fn.startswith("fermi_bridge_") or not fn.endswith(".asm"):
            continue
        lines = []
        for ln, raw in enumerate(open(os.path.join(KMOD, fn), encoding="utf-8"), 1):
            m = re.match(r"\s*include\s+'(fermi_bridge_[^']+)'", raw)
            if m and m.group(1) != "fermi_bridge_defs.inc":
                inc = os.path.join(KMOD, m.group(1))
                lines.extend((m.group(1), i, r) for i, r in enumerate(open(inc, encoding="utf-8"), 1))
            else:
                lines.append((fn, ln, raw))
        in_fn, pushes, sub_rsp, prol = None, 0, 0, False
        for f, ln, raw in lines:
            s = raw.split(";")[0].strip()
            if not s:
                continue
            if u16_dm.search(s) and "word" not in s.lower():
                raise AssertionError(f"u16 DRM field over-read at {f}:{ln}: {s}")
            mf = re.match(r"(?:kfunc|klfunc)\s+(\w+)", s)
            if mf:
                in_fn, pushes, sub_rsp, prol = mf.group(1), 0, 0, True
                continue
            if re.match(r"kendfunc\b", s):
                in_fn = None
                continue
            if not in_fn:
                continue
            if prol and re.match(r"push\s+(rbx|r12|r13|r14|r15)\b", s):
                pushes += 1
                continue
            ms = re.match(r"sub\s+rsp,\s*(\d+)\b", s) if prol else None
            if ms:
                sub_rsp, prol = int(ms.group(1)), False
                continue
            prol = False
            op = s.split()[0].lower()
            if op == "lea":
                continue
            for mm in re.finditer(r"(?:(byte|word|dword|qword)\s+)?\[rbp\s*-\s*(\d+)(?:\s*\+\s*(\d+))?[^\]]*\]", s):
                eff = int(mm.group(2)) - (int(mm.group(3)) if mm.group(3) else 0)
                w = {"byte": 1, "word": 2, "dword": 4, "qword": 8}.get(mm.group(1), 8 if re.search(r"\b(r[a-d]x|r[sd]i|r8|r9|r1[0-5])\b", s) else (1 if re.search(r"\b([a-d]l|r\d+b)\b", s) else 4))
                if -eff + w - 1 >= -pushes * 8:
                    raise AssertionError(f"ABI_SAVED_SLOT_CLOBBER at {f}:{ln} {in_fn}: {s}")
                if -eff < -(pushes * 8 + sub_rsp):
                    raise AssertionError(f"STACK_FRAME_UNDERFLOW at {f}:{ln} {in_fn}: {s}")


def main():
    rel = platform.release()
    check_fasm2_ring0_abi()
    run(["make", "-C", KMOD, "clean", "all"])
    assert os.path.isfile(KO) and os.path.getsize(KO) > 4096, "fermi_bridge.ko missing"

    mi = run(["modinfo", KO])
    assert "name:" in mi and "fermi_bridge" in mi, mi
    assert "import_ns:" in mi and "DMA_BUF" in mi, mi
    assert "pci:v000010DEd00000DEF" in mi, mi
    assert "Dual MIT/GPL" in mi, mi
    assert rel in mi, f"vermagic mismatch vs {rel}: {mi}"
    for line in mi.splitlines():
        if line.startswith("depends:"):
            deps = line.split(":", 1)[1].strip()
            assert deps == "", f"unexpected module deps: {deps}"

    # Verify zero R_X86_64_NONE (dropped/zeroed relocations from NOBITS .data/.rodata!)
    relas = run(["readelf", "-rW", KO])
    assert "R_X86_64_NONE" not in relas, "FATAL: R_X86_64_NONE detected in fermi_bridge.ko (dropped struct reloc!)"

    # Verify symbol hygiene: zero nouveau/i915/ttm references (only built-in vmlinux DRM/KMS helpers allowed)
    syms = run(["nm", "-u", KO])
    for bad in ("nouveau", "i915", "ttm_"):
        assert bad not in syms.lower(), f"forbidden external symbol {bad}"

    # Verify UAPI ABI header compiles cleanly in userspace C with -Werror
    with tempfile.TemporaryDirectory() as td:
        src = os.path.join(td, "abi_probe.c")
        exe = os.path.join(td, "abi_probe")
        with open(src, "w", encoding="utf-8") as f:
            f.write(ABI_PROBE_C)
        run(["gcc", "-O2", "-Wall", "-Wextra", "-Werror", "-I", KMOD, src, "-o", exe])
        abi_out = run([exe]).strip()
        assert abi_out.startswith("ABI_OK"), abi_out

    # Hard static safety ban: ZERO BAR3 (0x1714/0x100c80/0x80000006) + 0 .c files (100% pure FASM2 Ring-0!)
    assert not os.path.exists(os.path.join(KMOD, "fermi_bridge_bar3.c")), "Obsolete BAR3 file must stay deleted"
    c_files = [fn for fn in sorted(os.listdir(KMOD)) if fn.endswith(".c")]
    assert not c_files, f"kmod/ must be 100% pure FASM2 (0 .c files), found: {c_files}"
    banned_re = re.compile(r"(?i)\bbar3\w*|resource3|0x0*1714\b|0x0*100c80\b|0x80000006\b")
    for fn in sorted(os.listdir(KMOD)):
        if not fn.endswith((".asm", ".inc", ".h")):
            continue
        raw = open(os.path.join(KMOD, fn), encoding="utf-8").read()
        code = re.sub(r"/\*.*?\*/", "", raw, flags=re.S)
        code = re.sub(r"//.*|;.*", "", code)
        m = banned_re.search(code)
        assert not m, f"FORBIDDEN BAR3 token {m.group(0)!r} in {fn}"
    # Guard GF100 Ch0 TLB PDB format ((pd>>12)<<4 = pd>>8), bit31 CTRL poll & GTT SPT BAR1 offsets!
    uptr_src = open(os.path.join(KMOD, "fermi_bridge_userptr.asm"), encoding="utf-8").read()
    assert "(FD_VRAM_PD_PHYS shr 8)" in uptr_src, "NV_MMU_TLB_PDB must encode ((pd>>12)<<4) = shr 8!"
    assert "NV_MMU_TLB_CTRL], 0x80000000" in uptr_src, "TLB completion must poll 0x100CBC bit31!"
    abi_src = open(os.path.join(KMOD, "kmod_abi.inc"), encoding="utf-8").read()
    assert "FERMI_UPTR_GTT_SPT_OFF = 0x002FE000" in abi_src and "FERMI_FENCE_SPT_OFF    = 0x002FDFF8" in abi_src
    ko_str = run(["strings", KO])
    assert not re.search(r"(?i)\bbar3\b|resource3", ko_str), "Forbidden BAR3 string in fermi_bridge.ko"

    # Verify fermi_hw.sh & fermi_boot.sh block BAR3 and support safe boot controls
    hw_txt = open(os.path.join(ROOT, "tools", "fermi_hw.sh"), encoding="utf-8").read()
    assert "resource3" not in hw_txt, "fermi_hw.sh must never grant access to BAR3/resource3"
    assert "bridge-load-safe" in hw_txt and "no_evo=1" in hw_txt, "fermi_hw.sh missing bridge-load-safe"
    boot_txt = open(os.path.join(ROOT, "tools", "fermi_boot.sh"), encoding="utf-8").read()
    assert "resource3" not in boot_txt and "fermi.noboot" in boot_txt, "fermi_boot.sh safety guard missing"
    unit_txt = open(os.path.join(ROOT, "tools", "fermi-bridge-boot.service"), encoding="utf-8").read()
    assert "ExecStart=/usr/local/libexec/fermi-boot" in unit_txt, "systemd unit ExecStart mismatch"

    # Verify helper shell scripts syntax, hw_trace.py syntax & strict Loc4 <= 200
    for sh in ("tools/fermi_hw.sh", "tools/fermi_boot.sh", "tools/fermi_logbook.sh", "tools/install_hw_helper.sh", "tools/install_grub_failsafe.sh"):
        run(["bash", "-n", os.path.join(ROOT, sh)])
    hw_trace_py = os.path.join(ROOT, "tools", "hw_trace.py")
    assert os.path.isfile(hw_trace_py), "Missing tools/hw_trace.py"
    compile(open(hw_trace_py, encoding="utf-8").read(), hw_trace_py, "exec")
    loc_out = run_loc4(Path(ROOT))
    assert "0 over limit" in loc_out, loc_out

    print(f"[R1 PASS] fermi_bridge.ko ({os.path.getsize(KO)} B, Linux {rel}) + {abi_out}")
    print("[R1 PASS] ZERO BAR3/MMU tokens (source+binary), 0 nouveau deps, Loc4 <= 200, bash -n OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())

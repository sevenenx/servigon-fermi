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
    if (FERMI_BRIDGE_ABI_VER != 0x00030000U) return 1;
    if (FERMI_BRIDGE_MAX_GTT != (512ULL << 20)) return 2;
    if (sizeof(struct fermi_bridge_info) != 88) return 3;
    if (sizeof(struct fermi_dma_alloc) != 40) return 4;
    if (sizeof(struct fermi_dma_pages) != 24) return 5;
    if (sizeof(struct fermi_dma_free) != 8) return 6;
    if (sizeof(struct fermi_dma_export) != 16) return 7;
    if (sizeof(struct fermi_irq_ctl) != 8) return 8;
    if (sizeof(struct fermi_irq_wait) != 24) return 9;
    printf("ABI_OK info=%zu alloc=%zu pages=%zu ioc_info=0x%lx ioc_alloc=0x%lx ioc_wait=0x%lx\n",
           sizeof(struct fermi_bridge_info), sizeof(struct fermi_dma_alloc),
           sizeof(struct fermi_dma_pages), (unsigned long)FERMI_IOC_INFO,
           (unsigned long)FERMI_IOC_ALLOC_DMA, (unsigned long)FERMI_IOC_WAIT_IRQ);
    return 0;
}
"""


def run(cmd, cwd=ROOT):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"CMD FAILED ({r.returncode}): {cmd}\n{r.stdout}\n{r.stderr}")
    return r.stdout


def main():
    rel = platform.release()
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

    # Hard static safety ban: ZERO BAR3 / GPU-MMU TLB code anywhere in kmod/ or compiled .ko!
    assert not os.path.exists(os.path.join(KMOD, "fermi_bridge_bar3.c")), "Obsolete BAR3 file must stay deleted"
    banned_re = re.compile(
        r"(?i)\bbar3\w*|resource3|pci_iomap_wc_range|0x0*1714\b|0x0*100c(80|b8|bc)\b|"
        r"nv_mmu_pdb|nv_mmu_ctrl|0x80000006\b"
    )
    for fn in sorted(os.listdir(KMOD)):
        if not fn.endswith((".c", ".h")):
            continue
        raw = open(os.path.join(KMOD, fn), encoding="utf-8").read()
        code = re.sub(r"/\*.*?\*/", "", raw, flags=re.S)
        code = re.sub(r"//.*", "", code)
        m = banned_re.search(code)
        assert not m, f"FORBIDDEN BAR3/MMU token {m.group(0)!r} in {fn}"
    assert "pci_iomap_wc" not in syms.lower(), "Forbidden pci_iomap_wc* symbol in fermi_bridge.ko"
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
    for sh in ("tools/fermi_hw.sh", "tools/fermi_boot.sh", "tools/install_hw_helper.sh"):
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

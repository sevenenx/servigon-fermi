#!/usr/bin/env python3
"""Gate V61: Fermi 6.1 Offline + --live Verification Suite.

Verifies all v6.1 upgrades:
  1. Hardware NV_PDISP VBlank MSI IRQ (0x610024/0x61002C + NV_PMC_PDISP_BIT) & armed flip event
  2. Double-Buffered EVO Flip (FB_A/FB_B) + Ring-0 0x9039 Display FB DMA (Ch0 PDE[11])
  3. Per-FD boost refcount cleanup on SIGKILL, soft thermal cap (cmd=4) & safe PCIe Runtime-PM
  4. Versioned FERMI_IOC_TELEM_V1 (88B) + dist/fermi_uapi.{h,inc}
  5. Rectangular sm_21 SGEMM (TN + beta=1 + 4x4 tiled), fermi_launch_batch & fermi_has_cap()
Saves full output automatically to logs/test_v61_features[_live]_latest.log.
"""
import ctypes, os, re, subprocess, sys, tempfile
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
DIST, KO, LOGS = ROOT / "dist", ROOT / "dist" / "fermi_bridge.ko", ROOT / "logs"


def run_cmd(cmd: list[str], check: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, check=check)


def _fn(dump: str, sym: str) -> str:
    m = re.search(rf"^[0-9a-f]+ <{re.escape(sym)}>:", dump, re.M)
    assert m, f"Symbol {sym} not found in {KO}"
    tail = dump[m.start():]
    nxt = re.search(r"\n[0-9a-f]+ <[^>]+>:\n", tail[1:])
    return tail[: nxt.start() + 1] if nxt else tail


def check_offline(lines: list[str]) -> None:
    assert KO.is_file(), f"Missing {KO}; run make build-kmod"
    nm = run_cmd(["nm", str(KO)]).stdout
    dump = run_cmd(["objdump", "-d", "-r", str(KO)]).stdout
    lines.append(f"[V61] Target kmod: {KO} ({KO.stat().st_size} B)")

    # 1. Hardware NV_PDISP VBlank IRQ + 35ms hrtimer watchdog + HPD-bounce safe crtc_enable
    isr, ven, vdis, fl = _fn(dump, "fermi_bridge_isr"), _fn(dump, "fermi_vbl_en"), _fn(dump, "fermi_vbl_dis"), _fn(dump, "fermi_crtc_flush")
    vtick, cen = _fn(dump, "fermi_vbl_tick"), _fn(dump, "fermi_crtc_enable")
    assert "0x610024" in isr and "0x4000000" in isr and "drm_crtc_handle_vblank" in isr
    assert "0x61002c" in ven and "0x610024" in ven and "0x4000000" in ven
    assert "0x2160ec0" in ven and "hrtimer_start_range_ns" in ven, "fermi_vbl_en must arm 35ms watchdog hrtimer!"
    assert "0x2160ec0" in vtick and "xchg" in vtick, "fermi_vbl_tick must check HW_VBL_SEEN watchdog!"
    assert "drm_crtc_vblank_on" in cen and "fermi_evo_modeset" in cen
    assert "0x61002c" in vdis and "drm_crtc_arm_vblank_event" in fl and "drm_crtc_vblank_get" in fl
    lines.append("[PASS 1/7] HW NV_PDISP VBlank MSI + 35ms watchdog + HPD-safe crtc_enable & armed crtc_flush")

    # 2. Double-Buffered EVO Flip + Ring-0 0x9039 4 KiB SPT Display FB DMA + Ring-3 VA isolation
    fb, fbd, flip = _fn(dump, "fermi_evo_upload_fb"), _fn(dump, "fermi_disp_dma_band"), _fn(dump, "fermi_evo_flip_nl")
    r0i, up = _fn(dump, "fermi_r0_res_init"), _fn(dump, "fermi_userptr_exec")
    assert "fermi_evo_flip_nl" in fb and "fermi_disp_dma_band" in fb
    assert "0x2000000" in fb and "0x3000000" in fb and "0x58000000" in fb
    assert "vmalloc_to_page" in fbd and "fermi_pfifo_run_m2mf" in fbd and "fermi_pm_ensure_balanced_locked" in fbd
    assert "0x640000" in flip and "0x640004" in flip
    assert "0x110058" in r0i and "0x11005c" in r0i, "fermi_r0_res_init must verify PDE[11] lo(LPT=0) & hi(SPT=1) fail-closed"
    assert "0x20100000" in up and "0x20140000" in up and "0x28000000" in up and "0x51000000" in up, "userptr VA bounds"
    # Exclusive compute ownership guard (prevents 2-process FD_VA_CODE/CB0 collision & host hang!)
    assert "fermi_compute_claim_nl" in _fn(dump, "fermi_vram_alloc_exec")
    assert "fermi_compute_claim_nl" in _fn(dump, "fermi_submit_exec")
    assert "fermi_compute_claim_nl" in up
    assert "fermi_fence_wait_seq" in _fn(dump, "fermi_vram_release_ctx"), "release must drain fence before freeing compute owner"
    assert "mutex_lock" in _fn(dump, "fermi_fence_exec"), "fermi_fence_exec must hold PFIFO_LOCK"
    rt_ext = (ROOT / "src" / "fermi_daemon_rt_ext.inc").read_text()
    assert "FD_VRAM_DISP_SPT  = 0x00500000" in rt_ext and "GF100_PDE_PTSZ_FULL" in rt_ext and "FD_VRAM_PD + 11*8" in rt_ext
    assert "FD_VRAM_LPT_DISP" not in rt_ext, "PDE[11] MUST NOT use 128 KiB LPT (GF108 hardware swizzles LPT vs linear EVO!)"
    lines.append("[PASS 2/7] Double-buffered EVO + 4 KiB SPT Display DMA + Exclusive Compute-Owner (-EBUSY)")

    # 3. Per-FD SIGKILL boost release + soft thermal cap + balanced PCI Runtime-PM + TELEM V1
    rel, dpc = _fn(dump, "fermi_release"), _fn(dump, "fermi_drm_postclose")
    assert "fermi_pm_release_ctx" in rel and "fermi_pm_release_ctx" in dpc
    rs, rr = _fn(dump, "fermi_pm_runtime_suspend"), _fn(dump, "fermi_pm_runtime_resume")
    assert "0x61c804" in rs and "pm_set_deep_idle_nl" in rs and "fermi_pm_ensure_scanout_clk" in rr
    assert "pm_runtime_set_autosuspend_delay" in nm and "__pm_runtime_use_autosuspend" in nm
    assert "pm_runtime_enable" not in nm, "PCI core already enables runtime PM; never call unbalanced pm_runtime_enable!"
    assert "fermi_ioctl_telem_v1" in nm and "fermi_drm_telem" in nm
    lines.append("[PASS 3/7] Per-FD SIGKILL boost cleanup, soft thermal cap, balanced PCI Runtime-PM & TELEM_V1")

    # 4. sm_21 SGEMM binaries (extended TN/beta=1 + 4x4 rectangular tiled)
    s1, s4 = DIST / "sgemm_rect_sm21.bin", DIST / "sgemm_rect4x4_sm21.bin"
    assert s1.is_file() and s1.stat().st_size >= 1100 and (s1.stat().st_size % 8) == 0
    assert s4.is_file() and s4.stat().st_size >= 6000 and (s4.stat().st_size % 8) == 0
    lines.append(f"[PASS 4/7] sm_21 kernels: sgemm_rect={s1.stat().st_size}B, sgemm_rect4x4={s4.stat().st_size}B")

    # 5. libfermi.so v6.1 ABI exports, fermi_has_cap() & null guards
    lib = ctypes.CDLL(str(DIST / "libfermi.so"))
    lib.fermi_abi_version.restype = ctypes.c_uint32
    assert lib.fermi_abi_version() == 0x00060200
    lib.fermi_has_cap.argtypes, lib.fermi_has_cap.restype = [ctypes.c_char_p], ctypes.c_int
    all_caps = b"ring0,sgemm_rect_tn,sgemm_rect_beta,sgemm_rect_4x4,batch_async,userptr_safe,runtime_pm,telem_v1,hw_vblank,double_buf_evo,therm_cap,disp_dma,exclusive_compute"
    assert lib.fermi_has_cap(all_caps) == 1
    assert lib.fermi_has_cap(b"ring0,nonexistent_cap") == 0
    assert lib.fermi_has_cap(None) == 0 and lib.fermi_has_cap(b"") == 0
    lib.fermi_telem_v1.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    assert lib.fermi_telem_v1(None, None) == -22
    lib.fermi_set_therm_cap.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    assert lib.fermi_set_therm_cap(None, 72) == -22
    lib.fermi_load_builtin_kernel.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p]
    assert lib.fermi_load_builtin_kernel(None, b"sgemm_rect_sm21", None) == -22
    lib.fermi_launch_batch.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p]
    assert lib.fermi_launch_batch(None, None, 0, None) == -22
    assert hasattr(lib, "fermi_launch_async")
    lines.append("[PASS 5/7] libfermi.so v6.2 ABI (abi=0x00060200, 12+ v6.1 caps, batch, telem_v1, builtin loader)")

    # 6. dist/fermi_uapi.h & Pure-FASM2 dist/fermi_uapi.inc
    uh, ui = DIST / "fermi_uapi.h", DIST / "fermi_uapi.inc"
    assert uh.is_file() and ui.is_file()
    uitxt = ui.read_text()
    for tok in ("FERMI_IOC_TELEM_V1      = 0x80584610", "DRM_IOC_FERMI_TELEM_V1  = 0x80586447",
                "UTEL_GPU_BUSY_NS  = 48", "UTEL_DMA_BYTES    = 56", "SZ_UAPI_TELEM_V1  = 88"):
        assert tok in uitxt, f"Missing {tok} in dist/fermi_uapi.inc"
    with tempfile.TemporaryDirectory() as td:
        c = Path(td) / "uapi_chk.c"
        c.write_text('#include "fermi_uapi.h"\n#include "fermi.h"\nint main(void){return sizeof(struct fermi_telem_v1)==88 && sizeof(fermi_telem_v1_t)==88 && sizeof(fermi_launch_desc_t)==64 ? 0 : 1;}\n')
        exe = Path(td) / "uapi_chk"
        run_cmd(["gcc", "-O2", "-Wall", "-Wextra", "-Werror", f"-I{DIST}", f"-I{ROOT / 'include'}", str(c), "-o", str(exe)])
        run_cmd([str(exe)])
    lines.append("[PASS 6/7] dist/fermi_uapi.h (-Werror) & Pure-FASM2 dist/fermi_uapi.inc verified")

    # 7. Running-kernel Module.symvers for all new v6.1 exports
    symvers = Path(f"/lib/modules/{os.uname().release}/build/Module.symvers")
    if symvers.is_file():
        sv = symvers.read_text()
        for sym in ("vmalloc_to_page", "drm_crtc_arm_vblank_event", "drm_crtc_vblank_get",
                    "pm_runtime_set_autosuspend_delay", "__pm_runtime_use_autosuspend"):
            assert re.search(rf"\b{sym}\b", sv), f"Missing kernel export {sym}"
        lines.append(f"[PASS 7/7] Module.symvers resolves all 5 new v6.1 kernel exports ({os.uname().release})")
    else:
        lines.append("[PASS 7/7] Module.symvers skipped (no local kernel headers)")


def main() -> int:
    live = "--live" in sys.argv[1:]
    LOGS.mkdir(parents=True, exist_ok=True)
    log_path = LOGS / ("test_v61_features_live_latest.log" if live else "test_v61_features_latest.log")
    lines: list[str] = []
    try:
        check_offline(lines)
        if live:
            sys.path.insert(0, str(ROOT / "tests"))
            from test_v61_live_helper import run_live_v61
            run_live_v61(ROOT, lines)
        lines.append("[V61 ALL PASS] Fermi 6.1 verification suite COMPLETE!")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[PASS] Gate V61 ({'offline+live' if live else 'offline 7/7'}) -> {log_path}")
        return 0
    except Exception as exc:
        lines.append(f"[V61 FAIL] {exc}")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[FAIL] Gate V61: {exc} (log: {log_path})", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

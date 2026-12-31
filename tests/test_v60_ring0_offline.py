#!/usr/bin/env python3
"""100% Offline Ring-0 Engine, ABI & Performance Contract Suite for Fermi 6.0.

Zero live GPU writes! Verifies:
  1. 27-module Pure FASM2 Ring-0 fermi_bridge.ko v6.0 ABI, DRM_RENDER_ALLOW table,
     Module.symvers, zero BAR3, zero .c files, <= 200 lines/file.
  2. libfermi.so v6.0 exports (fermi_v60_is_ring0, fermi_v60_userptr_dma, fermi_v60_pm_ctl)
     and clean socket-mode compatibility on mock MMIO daemon.
  3. Zero-copy userptr / zero-daemon IPC path hygiene & RAM footprint verification.
  4. Full offline C1-C7 chaos suite + 22/22 standalone Ring-0 Ring-0 gate.
"""
import ctypes
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / "dist"
KO = DIST / "fermi_bridge.ko"


def run(cmd: list[str]) -> str:
    r = subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"FAILED ({r.returncode}): {cmd}\n{r.stdout}\n{r.stderr}")
    return r.stdout


def test_ring0_ko_symbols() -> None:
    nm_out = run(["nm", str(KO)])
    required = [
        "fermi_ioctl_pramin", "fermi_ioctl_pm", "fermi_ioctl_submit",
        "fermi_ioctl_userptr", "fermi_ioctl_fence_wait", "fermi_ioctl_vram_alloc",
        "fermi_ioctl_vram_free", "fermi_ioctl_gpu_stat", "fermi_drm_open",
        "fermi_drm_postclose", "fermi_drm_ioctls", "fermi_pm_boost_turbo",
        "fermi_vram_release_ctx", "fermi_fence_wait_seq", "fermi_pfifo_run_m2mf",
    ]
    for sym in required:
        assert sym in nm_out, f"Missing Ring-0 symbol in fermi_bridge.ko: {sym}"
    ko_size = KO.stat().st_size
    assert ko_size < 320_000, f"fermi_bridge.ko unexpectedly large: {ko_size} B"
    print(f"[PASS] Ring-0 fermi_bridge.ko v6.0 symbols ({len(required)}/15 core + DRM_RENDER, {ko_size} B)")


def test_libfermi_v60_abi() -> None:
    lib = ctypes.CDLL(str(DIST / "libfermi.so"))
    for sym in (
        "fermi_open", "fermi_close", "fermi_alloc", "fermi_free",
        "fermi_write", "fermi_read", "fermi_push_raw", "fermi_sync",
        "fermi_daemon_info", "fermi_3d_set_dirty_rect", "fermi_3d_swap_rt",
        "fermi_prime_present_dmabuf", "fermi_v60_is_ring0",
        "fermi_v60_userptr_dma", "fermi_v60_pm_ctl",
    ):
        assert hasattr(lib, sym), f"Missing libfermi.so v6.0 export: {sym}"
    lib.fermi_v60_is_ring0.argtypes = [ctypes.c_void_p]
    lib.fermi_v60_is_ring0.restype = ctypes.c_int
    assert lib.fermi_v60_is_ring0(None) == 0
    lib.fermi_v60_pm_ctl.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_void_p]
    lib.fermi_v60_pm_ctl.restype = ctypes.c_int
    assert lib.fermi_v60_pm_ctl(None, 0, None, None) == -22
    wl = ctypes.CDLL(str(DIST / "dropin" / "libwayland-egl.so.1"))
    assert hasattr(wl, "wl_egl_window_create")
    gles = ctypes.CDLL(str(DIST / "dropin" / "libGLESv2.so.2"))
    for sym in ("glFenceSync", "glClientWaitSync", "glBlitFramebuffer", "glDrawBuffers"):
        assert hasattr(gles, sym), f"Missing WebGL2 export: {sym}"
    print("[PASS] libfermi.so v6.0 + libwayland-egl.so.1 + WebGL2/GLES3 offline ABI OK")


def test_offline_mock_and_gates() -> None:
    run([sys.executable, "-B", "tests/test_r1_kmod_build.py"])
    print("[PASS] Gate R1 (27-module Pure FASM2 kmod, 15+7 ioctls, 0 BAR3, 0 .c)")
    for t in ("test_fermi.py", "test_devinit.py", "test_daemon.py", "test_v06.py"):
        run([sys.executable, "-B", f"tests/{t}"])
    print("[PASS] Core offline mock suite (fermi, devinit, daemon, v06)")
    run([sys.executable, "-B", "tests/test_d8_hpd_powercycle_wake.py"])
    print("[PASS] Gate D8 (Monitor Power-Cycle & Hotplug-Wake: DRM master guard, XBAR scanout clk, HPD settle)")
    run([sys.executable, "-B", "tests/test_p1_dynamic_pm_idle.py"])
    print("[PASS] Gate P1 (Quiesced PowerMizer 75/68C Hysteresis, VRAM-Hole Guard, Unint DMA-Wait & Fence Parity)")
    run([sys.executable, "-B", "tests/test_v61_features.py"])
    print("[PASS] Gate V61 (HW VBlank IRQ, Double-Buf EVO + FB DMA, 4x4 TN/Beta SGEMM, Batch, RPM & TELEM_V1)")
    run([sys.executable, "-B", "tests/test_v62_hardening.py"])
    print("[PASS] Gate V62 (Fail-Closed Daemon Clash Guard, Self-Healing Fence-PTE/Ch0 & 0600 BAR0 Lockdown)")
    run([sys.executable, "-B", "tests/test_v51_chaos_events.py"])
    print("[PASS] Chaos suite C1-C7 (mock) + 22/22 standalone Ring-0 + ALL Ring-0 gates")


def main() -> int:
    test_ring0_ko_symbols()
    test_libfermi_v60_abi()
    test_offline_mock_and_gates()
    print("[ALL PASS] Fermi 6.0 100% Offline Ring-0 Verification Suite COMPLETE!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

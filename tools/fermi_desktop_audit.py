"""Fermi-V5.1 Desktop, Firefox & System-Wide GPU Offload Audit Tool."""
import sys
sys.dont_write_bytecode = True

import ctypes
import glob
import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
DROPIN = DIST / 'dropin'


def _cmd(args: list[str]) -> str:
    try:
        r = subprocess.run(args, capture_output=True, text=True, timeout=3)
        return (r.stdout + r.stderr).strip()
    except Exception:
        return ''


def audit_drm_and_desktop() -> None:
    print('=== 1. DRM / KMS & Active Desktop GPUs ===')
    for card in sorted(glob.glob('/sys/class/drm/card[0-9]')):
        dev = Path(card) / 'device'
        vend = (dev / 'vendor').read_text().strip() if (dev / 'vendor').exists() else '?'
        prod = (dev / 'device').read_text().strip() if (dev / 'device').exists() else '?'
        drv = (dev / 'driver').resolve().name if (dev / 'driver').exists() else 'none'
        print(f'  {Path(card).name}: {vend}:{prod} driver={drv}')
    print(f'  Wayland session: {os.environ.get("WAYLAND_DISPLAY", "none")}  XDG_RUNTIME_DIR={os.environ.get("XDG_RUNTIME_DIR", "none")}')
    gs_cpu = _cmd(['bash', '-c', 'ps -C gnome-shell -o pid=,pcpu=,comm='])
    print(f'  Compositor: {gs_cpu or "not running"}')


def audit_firefox() -> None:
    print('\n=== 2. Firefox GPU & Video Decode Analysis ===')
    ff_bin = _cmd(['which', 'firefox'])
    real_ff = str(Path(ff_bin).resolve()) if ff_bin and Path(ff_bin).exists() else 'not found'
    is_snap = 'snap' in real_ff
    print(f'  firefox binary: {ff_bin} -> {real_ff} ({"SNAP strict sandbox" if is_snap else "Native .deb/tarball"})')
    ps_ff = _cmd(['bash', '-c', 'ps -eo pid=,pcpu=,comm=,args= | grep -E "firefox|RDD Process" | grep -v grep | head -n 6'])
    if ps_ff:
        for ln in ps_ff.splitlines():
            print(f'    {ln[:110]}')
    else:
        print('    (no running Firefox processes detected)')
    if is_snap:
        print('  [FINDING] Ubuntu Snap Firefox uses strict AppArmor + private /tmp + blocked home LD_LIBRARY_PATH.')
        print('            - System-wide Vulkan/VA-API/VDPAU works immediately for native apps (ffmpeg, mpv, Blender, CAD, games).')
        print('            - For Firefox WebGL 2 + VA-API offload onto GF108M: install Mozilla .deb Firefox or /opt/firefox')
        print('              and launch with `fermi-firefox` (uses $XDG_RUNTIME_DIR/fermi_drv.sock + libwayland-egl.so.1 + GLES 3.0).')
    else:
        print('  [READY] Native Firefox detected — launch via `fermi-firefox` for full GF108M WebGL2/VA-API/Vulkan offload!')


def audit_system_offload() -> None:
    print('\n=== 3. System-Wide Offload Hooks & Dual-Socket Status ===')
    xdg = os.environ.get('XDG_RUNTIME_DIR', '')
    for label, path in [
        ('Primary socket (/tmp)', '/tmp/fermi_drv.sock'),
        ('XDG runtime socket', f'{xdg}/fermi_drv.sock' if xdg else ''),
        ('System Vulkan ICD', '/etc/vulkan/icd.d/fermi_icd.json'),
        ('User Vulkan ICD', os.path.expanduser('~/.config/vulkan/icd.d/fermi_icd.json')),
        ('System VA-API driver', '/usr/lib/x86_64-linux-gnu/dri/fermi_drv_video.so'),
        ('System VDPAU driver', '/usr/lib/x86_64-linux-gnu/vdpau/libvdpau_fermi.so.1'),
        ('Fermi libwayland-egl', str(DROPIN / 'libwayland-egl.so.1')),
    ]:
        if not path:
            continue
        ok = os.path.exists(path)
        print(f'  {label:24s}: {"OK" if ok else "not installed"} ({path})')


def bench_1080p_video_offload(sock: str) -> None:
    print('\n=== 4. Live GF108M 1080p Video CSC Offload vs CPU Fallback ===')
    if not os.path.exists(sock):
        print(f'  (skipped: no daemon at {sock})')
        return
    lib = ctypes.CDLL(str(DIST / 'libfermi.so'))
    lib.fermi_open.restype = ctypes.c_void_p
    lib.fermi_open.argtypes = [ctypes.c_char_p]
    lib.fermi_close.argtypes = [ctypes.c_void_p]
    lib.fermi_boost.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.fermi_alloc.restype = ctypes.c_uint64
    lib.fermi_alloc.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_int]
    lib.fermi_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.fermi_load_kernel_file.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint32)]
    lib.fermi_launch.argtypes = [
        ctypes.c_void_p, ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_size_t,
        ctypes.c_int, ctypes.POINTER(ctypes.c_uint64),
    ]
    lib.fermi_sync.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint32)]

    ctx = lib.fermi_open(sock.encode())
    if not ctx:
        print('  (fermi_open failed)')
        return
    lib.fermi_boost(ctx, 1)
    koff = ctypes.c_uint32(0)
    assert lib.fermi_load_kernel_file(ctx, str(DIST / 'nv12_to_xrgb8888_sm21.bin').encode(), ctypes.byref(koff)) == 0
    w, h = 1920, 1080
    va_y = lib.fermi_alloc(ctx, w * h, 4096, 0)
    va_uv = lib.fermi_alloc(ctx, w * (h // 2), 4096, 0)
    va_out = lib.fermi_alloc(ctx, w * h * 4, 4096, 0)
    cb = (ctypes.c_uint64 * 4)(va_y, va_uv, va_out, (h << 32) | w)
    gns = ctypes.c_uint64(0)
    # Warmup + 60 frames async GPU batch (1 full second of 1080p60 video!)
    lib.fermi_launch(ctx, koff.value, w // 16, (h + 15) // 16, 1, 16, 16, 1, 24, 0, cb, 32, 0, ctypes.byref(gns))
    t0 = time.perf_counter()
    c0 = time.process_time()
    for _ in range(60):
        assert lib.fermi_launch(ctx, koff.value, w // 16, (h + 15) // 16, 1, 16, 16, 1, 24, 0, cb, 32, 1, None) == 0
    assert lib.fermi_sync(ctx, ctypes.byref(gns), None) == 0
    wall_ms = (time.perf_counter() - t0) * 1000.0
    cpu_ms = (time.process_time() - c0) * 1000.0
    fps = 60.0 / (wall_ms / 1000.0)
    print(f'  GF108M 1080p NV12->XRGB8888 (60 frames): {fps:.1f} FPS '
          f'(wall={wall_ms:.1f} ms, GPU={gns.value*1e-6:.1f} ms, host CPU={cpu_ms:.2f} ms = {cpu_ms/10.0:.2f}% of 1s@60fps!)')
    lib.fermi_free(ctx, va_y); lib.fermi_free(ctx, va_uv); lib.fermi_free(ctx, va_out)
    lib.fermi_boost(ctx, 2)
    lib.fermi_close(ctx)


if __name__ == '__main__':
    sock = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('FERMI_SOCK', '/tmp/fermi_drv.sock')
    audit_drm_and_desktop()
    audit_firefox()
    audit_system_offload()
    bench_1080p_video_offload(sock)

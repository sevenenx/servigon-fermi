"""Head-to-head live GF108M benchmark: Fermi-V5.1 vs Fermi-V5.0 baseline."""
import sys
sys.dont_write_bytecode = True

import ctypes
import os
import signal
import socket
import subprocess
import tempfile
import time
from pathlib import Path

V51_ROOT = Path(__file__).resolve().parent.parent
V50_ROOT = Path('../servigon-fermi')
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'


class Fermi3DState(ctypes.Structure):
    _fields_ = [
        ('width', ctypes.c_uint32), ('height', ctypes.c_uint32), ('pitch', ctypes.c_uint32),
        ('fb_va', ctypes.c_uint64), ('rt_bl_va', ctypes.c_uint64), ('zeta_va', ctypes.c_uint64),
        ('vp_off', ctypes.c_uint32), ('fp_off', ctypes.c_uint32), ('next_tic', ctypes.c_uint32),
    ]


class FermiMesh(ctypes.Structure):
    _fields_ = [
        ('v_va', ctypes.c_uint64), ('v_bytes', ctypes.c_uint32),
        ('i_va', ctypes.c_uint64), ('i_bytes', ctypes.c_uint32), ('i_count', ctypes.c_uint32),
    ]


class Fermi3DDraw(ctypes.Structure):
    _fields_ = [
        ('mesh', FermiMesh),
        ('vp_off', ctypes.c_uint32), ('vp_gpr', ctypes.c_uint32),
        ('fp_off', ctypes.c_uint32), ('fp_gpr', ctypes.c_uint32),
        ('vp_cb0', ctypes.c_void_p), ('vp_cb0_words', ctypes.c_uint32),
        ('fp_cb0', ctypes.c_void_p), ('fp_cb0_words', ctypes.c_uint32),
        ('tex_slot', ctypes.c_uint32), ('flags', ctypes.c_uint32),
        ('v_stride', ctypes.c_uint32), ('first_vtx', ctypes.c_uint32), ('vtx_count', ctypes.c_uint32),
    ]


def _wait_sock(sp: str) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < 4.0:
        if os.path.exists(sp):
            try:
                with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
                    s.connect(sp); return
            except OSError:
                pass
        time.sleep(0.015)
    raise TimeoutError(sp)


def _measure_child(root: Path, sock: str, mode: str) -> dict:
    """Run microbenchmark inside a clean child so libfermi.so from v5.0/v5.1 never collides."""
    lib = ctypes.CDLL(str(root / 'dist' / 'libfermi.so'))
    lib.fermi_open.restype = ctypes.c_void_p
    lib.fermi_open.argtypes = [ctypes.c_char_p]
    lib.fermi_close.argtypes = [ctypes.c_void_p]
    lib.fermi_boost.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.fermi_alloc.restype = ctypes.c_uint64
    lib.fermi_alloc.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_int]
    lib.fermi_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.fermi_write.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
    lib.fermi_read.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
    lib.fermi_push_raw.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint64)]
    lib.fermi_push_raw_async.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32]
    lib.fermi_sync.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint32)]
    lib.fermi_3d_init.argtypes = [ctypes.c_void_p, ctypes.POINTER(Fermi3DState), ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p]
    lib.fermi_3d_render_custom.argtypes = [
        ctypes.c_void_p, ctypes.POINTER(Fermi3DState), ctypes.POINTER(Fermi3DDraw),
        ctypes.c_uint32, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_uint64),
    ]
    lib.fermi_3d_read_rgba.argtypes = [ctypes.c_void_p, ctypes.POINTER(Fermi3DState), ctypes.c_void_p]
    has_dr = hasattr(lib, 'fermi_3d_set_dirty_rect')
    if has_dr:
        lib.fermi_3d_set_dirty_rect.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]

    ctx = lib.fermi_open(sock.encode())
    assert ctx, 'fermi_open failed'
    lib.fermi_boost(ctx, 1)

    # 1. Raw 0x9197 pushbuffer roundtrip latency (200 iters)
    nop_pb = (ctypes.c_uint32 * 2)(0x20012000 | (1 << 13), 0x9197)
    gns = ctypes.c_uint64(0)
    for _ in range(10):
        assert lib.fermi_push_raw(ctx, nop_pb, 2, ctypes.byref(gns)) == 0
    t0 = time.perf_counter()
    for _ in range(200):
        assert lib.fermi_push_raw(ctx, nop_pb, 2, ctypes.byref(gns)) == 0
    push_us = (time.perf_counter() - t0) * 1e6 / 200.0

    # 2. 8 MiB VRAM upload + 8 MiB VRAM readback (fermi_write / fermi_read)
    sz = 8 << 20
    va = lib.fermi_alloc(ctx, sz, 4096, 0)
    buf = (ctypes.c_ubyte * sz)()
    assert lib.fermi_write(ctx, va, buf, sz) == 0
    assert lib.fermi_read(ctx, va, buf, sz) == 0
    t0 = time.perf_counter()
    for _ in range(4):
        assert lib.fermi_write(ctx, va, buf, sz) == 0
    wr_mbs = (4 * 8.0) / (time.perf_counter() - t0)
    t0 = time.perf_counter()
    for _ in range(4):
        assert lib.fermi_read(ctx, va, buf, sz) == 0
    rd_mbs = (4 * 8.0) / (time.perf_counter() - t0)
    lib.fermi_free(ctx, va)

    # 3. 720p Multi-Draw 3D (64 draws/frame + detile + readback)
    st = Fermi3DState()
    assert lib.fermi_3d_init(ctx, ctypes.byref(st), 1280, 720, str(root / 'dist').encode()) == 0
    v_va = lib.fermi_alloc(ctx, 4096, 256, 0)
    verts = (ctypes.c_float * 48)(
        -0.5, -0.5, 0.5, 1.0, 0, 0, 1, 0, 1, 0.2, 0.2, 1, 0, 0, 0, 0,
         0.5, -0.5, 0.5, 1.0, 0, 0, 1, 0, 0.2, 1, 0.2, 1, 1, 0, 0, 0,
         0.0,  0.5, 0.5, 1.0, 0, 0, 1, 0, 0.2, 0.2, 1, 1, 0.5, 1, 0, 0,
    )
    lib.fermi_write(ctx, v_va, verts, ctypes.sizeof(verts))
    draws = (Fermi3DDraw * 64)()
    cb = (ctypes.c_float * 32)(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1,
                               1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
    for i in range(64):
        draws[i].mesh.v_va = v_va; draws[i].mesh.v_bytes = ctypes.sizeof(verts)
        draws[i].vp_off = st.vp_off; draws[i].vp_gpr = 32
        draws[i].fp_off = st.fp_off; draws[i].fp_gpr = 32
        draws[i].vp_cb0 = ctypes.addressof(cb); draws[i].vp_cb0_words = 32
        draws[i].flags = 12; draws[i].v_stride = 64; draws[i].vtx_count = 3
    clr = (ctypes.c_float * 4)(0.1, 0.12, 0.18, 1.0)
    fb = (ctypes.c_ubyte * (1280 * 720 * 4))()
    for _ in range(3):
        assert lib.fermi_3d_render_custom(ctx, ctypes.byref(st), draws, 64, clr, 3, 1, ctypes.byref(gns)) == 0
    t0 = time.perf_counter()
    for _ in range(25):
        assert lib.fermi_3d_render_custom(ctx, ctypes.byref(st), draws, 64, clr, 3, 1, ctypes.byref(gns)) == 0
        assert lib.fermi_3d_read_rgba(ctx, ctypes.byref(st), fb) == 0
    fps_full = 25.0 / (time.perf_counter() - t0)

    fps_dirty = fps_full
    if has_dr:
        lib.fermi_3d_set_dirty_rect(ctx, 320, 180, 640, 360)
        t0 = time.perf_counter()
        for _ in range(25):
            assert lib.fermi_3d_render_custom(ctx, ctypes.byref(st), draws, 64, clr, 3, 1, ctypes.byref(gns)) == 0
        fps_dirty = 25.0 / (time.perf_counter() - t0)
        lib.fermi_3d_set_dirty_rect(ctx, 0, 0, 0, 0)

    lib.fermi_free(ctx, v_va)
    lib.fermi_boost(ctx, 0)
    lib.fermi_close(ctx)
    return {'mode': mode, 'push_us': round(push_us, 1), 'wr_mbs': round(wr_mbs, 1),
            'rd_mbs': round(rd_mbs, 1), 'fps_full': round(fps_full, 1), 'fps_dirty': round(fps_dirty, 1)}


def _run_suite(root: Path, label: str) -> dict:
    with tempfile.TemporaryDirectory(prefix='fermi_cmp_') as td:
        sp = str(Path(td) / 'f.sock')
        d = subprocess.Popen([str(root / 'dist' / 'fermi-daemon'), BAR0, BAR1, sp, '--live'],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            _wait_sock(sp)
            r = subprocess.run([sys.executable, '-B', __file__, '--worker', str(root), sp, label],
                               capture_output=True, text=True)
            if r.returncode != 0:
                raise RuntimeError(f'{label} worker rc={r.returncode}:\nSTDOUT:\n{r.stdout}\nSTDERR:\n{r.stderr}')
            return eval(r.stdout.strip().splitlines()[-1])
        finally:
            if (root / 'dist' / 'fermi-client').exists():
                subprocess.run([str(root / 'dist' / 'fermi-client'), sp, '--shutdown'],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=5)
            try:
                d.wait(timeout=3)
            except subprocess.TimeoutExpired:
                d.kill()


if __name__ == '__main__':
    if len(sys.argv) >= 5 and sys.argv[1] == '--worker':
        print(_measure_child(Path(sys.argv[2]), sys.argv[3], sys.argv[4]))
        raise SystemExit(0)
    r50 = _run_suite(V50_ROOT, 'v5.0')
    r51 = _run_suite(V51_ROOT, 'v5.1')
    print(f'v5.0: {r50}')
    print(f'v5.1: {r51}')
    print(f'SPEEDUP push_us={r50["push_us"]/r51["push_us"]:.2f}x  '
          f'wr_mbs={r51["wr_mbs"]/r50["wr_mbs"]:.2f}x  '
          f'rd_mbs={r51["rd_mbs"]/r50["rd_mbs"]:.2f}x  '
          f'3d_720p_e2e={r51["fps_full"]/r50["fps_full"]:.2f}x  '
          f'3d_720p_dirty={r51["fps_dirty"]/r50["fps_full"]:.2f}x')

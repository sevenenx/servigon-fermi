"""Grind M5 Live Test: Drop-in dist/dropin/libGL.so.1 + GLX 1.4 running Classic Unmodified glxgears!"""
import sys
sys.dont_write_bytecode = True

import os
import re
import struct
import subprocess
import time
import zlib
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
DROPIN = DIST / 'dropin'
EVIDENCE = DRV_ROOT / 'evidence'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_m5_glx.sock'
RAW_OUT = '/tmp/m5_glxgears.rgba'
PNG_OUT = EVIDENCE / 'm5_glxgears.png'


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def main() -> int:
    # 1. Verify glxgears_std links ONLY standard system -lGL -lX11 -lm (0 libfermi!)
    ldd_sys = subprocess.check_output(['ldd', str(DIST / 'glxgears_std')], text=True)
    assert 'libfermi' not in ldd_sys, f'glxgears_std must not link libfermi:\n{ldd_sys}'
    env_ld = os.environ.copy()
    env_ld['LD_LIBRARY_PATH'] = str(DROPIN)
    ldd_drop = subprocess.check_output(['ldd', str(DIST / 'glxgears_std')], env=env_ld, text=True)
    assert str(DROPIN / 'libGL.so.1') in ldd_drop, ldd_drop

    if os.path.exists(SOCK):
        os.unlink(SOCK)
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if os.path.exists(SOCK):
                break
            time.sleep(0.05)
        assert os.path.exists(SOCK), 'fermi-daemon socket did not appear'

        env = os.environ.copy()
        env['LD_LIBRARY_PATH'] = str(DROPIN)
        env['FERMI_SOCK'] = SOCK
        if os.path.exists(RAW_OUT):
            os.unlink(RAW_OUT)

        r = subprocess.run([str(DIST / 'glxgears_std'), RAW_OUT, '80'], env=env,
                           capture_output=True, text=True, timeout=30)
        assert r.returncode == 0, f'glxgears_std failed ({r.returncode}):\n{r.stdout}\n{r.stderr}'
        print(r.stdout.strip())
        assert 'GLXGEARS_DEV=Fermi-Servigon | NVIDIA GF108M' in r.stdout, r.stdout
        m = re.search(r'gpu_fps=([0-9.]+)\s+present_fps=([0-9.]+)', r.stdout)
        assert m, f'Missing FPS output: {r.stdout}'
        gpu_fps, pres_fps = float(m.group(1)), float(m.group(2))
        assert gpu_fps >= 60.0, f'Expected >= 60 FPS GPU render, got {gpu_fps}'

        rgba = Path(RAW_OUT).read_bytes()
        assert len(rgba) == 300 * 300 * 4
        _write_png(PNG_OUT, 300, 300, rgba)
        os.unlink(RAW_OUT)

        red_px = grn_px = blu_px = 0
        for off in range(0, len(rgba), 4):
            r0, g0, b0 = rgba[off], rgba[off + 1], rgba[off + 2]
            if r0 > 120 and r0 > g0 + 60 and r0 > b0 + 60:
                red_px += 1
            elif g0 > 120 and g0 > r0 + 50 and g0 > b0 + 50:
                grn_px += 1
            elif b0 > 120 and b0 > r0 + 50 and b0 > g0 + 30:
                blu_px += 1
        print(f'[M5] Saved {PNG_OUT} (gpu_fps={gpu_fps:.1f}, present_fps={pres_fps:.1f}, R={red_px}, G={grn_px}, B={blu_px})')
        assert red_px > 1000 and grn_px > 500 and blu_px > 500, f'Missing gears: R={red_px} G={grn_px} B={blu_px}'
        print('[M5] CLASSIC UNMODIFIED glxgears PASSED LIVE ON GF108M VIA DROP-IN libGL.so.1!')
        return 0
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=5)
        except subprocess.TimeoutExpired:
            daemon.terminate()
            try:
                daemon.wait(timeout=2)
            except subprocess.TimeoutExpired:
                daemon.kill()
        if os.path.exists(SOCK):
            os.unlink(SOCK)


if __name__ == '__main__':
    raise SystemExit(main())

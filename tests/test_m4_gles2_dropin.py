"""Grind M4 Live Test: Drop-in dist/dropin/libEGL.so.1 + libGLESv2.so.2 (ES2 Gears + FBO RTT)."""
import sys
sys.dont_write_bytecode = True

import os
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
SOCK = '/tmp/fermi_m4_gles2.sock'
RAW_OUT = '/tmp/m4_es2gears.rgba'
PNG_OUT = EVIDENCE / 'm4_es2gears.png'


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def main() -> int:
    # 1. Verify es2gears_dropin is a pure standard ES2 app (zero libfermi link!) and swaps cleanly via LD_LIBRARY_PATH
    ldd_sys = subprocess.check_output(['ldd', str(DIST / 'es2gears_dropin')], text=True)
    assert 'libfermi' not in ldd_sys, f'es2gears_dropin must not link libfermi:\n{ldd_sys}'
    env_ld = os.environ.copy()
    env_ld['LD_LIBRARY_PATH'] = str(DROPIN)
    ldd_drop = subprocess.check_output(['ldd', str(DIST / 'es2gears_dropin')], env=env_ld, text=True)
    assert str(DROPIN / 'libEGL.so.1') in ldd_drop and str(DROPIN / 'libGLESv2.so.2') in ldd_drop, ldd_drop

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

        r = subprocess.run([str(DIST / 'es2gears_dropin'), RAW_OUT, '24'], env=env,
                           capture_output=True, text=True, timeout=30)
        assert r.returncode == 0, f'es2gears_dropin failed ({r.returncode}):\n{r.stdout}\n{r.stderr}'
        print(r.stdout.strip())
        assert 'ES2_DROPIN_DEV=Fermi-Servigon' in r.stdout, r.stdout
        assert 'ES2_DROPIN_OK frames=24' in r.stdout, r.stdout
        assert 'ES2_FBO_RTT_PX=(0,0,0)' not in r.stdout, f'FBO render-to-texture was black!\n{r.stdout}'

        rgba = Path(RAW_OUT).read_bytes()
        assert len(rgba) == 640 * 480 * 4
        _write_png(PNG_OUT, 640, 480, rgba)
        os.unlink(RAW_OUT)

        # Verify Red, Green, Blue gears AND upper-right FBO PIP quad pixels!
        red_px = grn_px = blu_px = pip_lit = 0
        for y in range(480):
            for x in range(640):
                off = (y * 640 + x) * 4
                r0, g0, b0 = rgba[off], rgba[off + 1], rgba[off + 2]
                if x > 510 and y < 110:
                    if r0 + g0 + b0 > 120:
                        pip_lit += 1
                else:
                    if r0 > 130 and g0 < 90 and b0 < 90:
                        red_px += 1
                    elif g0 > 120 and r0 < 90 and b0 < 100:
                        grn_px += 1
                    elif b0 > 150 and b0 > r0 + 50 and b0 > g0 + 40:
                        blu_px += 1
        print(f'[M4] Saved {PNG_OUT} (red={red_px}, grn={grn_px}, blu={blu_px}, fbo_pip={pip_lit})')
        assert red_px > 2000 and grn_px > 1000 and blu_px > 1000, f'Missing gears: R={red_px} G={grn_px} B={blu_px}'
        assert pip_lit > 1000, f'FBO PIP textured quad missing: {pip_lit}'
        print('[M4] ALL DROP-IN libEGL.so.1 + libGLESv2.so.2 + FBO RTT CHECKS PASSED LIVE ON GF108M!')
        return 0
    finally:
        daemon.terminate()
        try:
            daemon.wait(timeout=5)
        except subprocess.TimeoutExpired:
            daemon.kill()
        if os.path.exists(SOCK):
            os.unlink(SOCK)


if __name__ == '__main__':
    raise SystemExit(main())

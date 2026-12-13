#!/usr/bin/env python3
"""Gate D6 Live Test: Unmodified OpenGL 3.3/4.2 Core Engine Scene via fermi-run on GF108M."""
import os
import struct
import subprocess
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist'
EVID = ROOT / 'evidence'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_d6_test.sock'
RAW = Path('/tmp/fermi_d6_gl33.rgba')


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(rows, 6)) + chunk(b'IEND', b'')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def main() -> None:
    Path(SOCK).unlink(missing_ok=True)
    RAW.unlink(missing_ok=True)
    # Verify gl33_engine_demo is linked ONLY against standard system libGL (zero libfermi!)
    ldd = subprocess.run(['readelf', '-d', str(DIST / 'gl33_engine_demo')], capture_output=True, text=True).stdout
    assert 'libfermi' not in ldd and 'libGL.so.1' in ldd, 'gl33_engine_demo must be pure standard OpenGL!'

    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start'
        env = os.environ.copy()
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"
        r = subprocess.run([str(DIST / 'gl33_engine_demo'), str(RAW)], env=env, capture_output=True, text=True, timeout=15)
        print(r.stdout.strip())
        if r.stderr:
            print(r.stderr.strip())
        assert r.returncode == 0, f'gl33_engine_demo failed ({r.returncode})'
        assert 'Fermi-Servigon' in r.stdout and ('GLSL=4.20' in r.stdout or 'GLSL=4.50' in r.stdout)
        assert RAW.exists() and RAW.stat().st_size == 512 * 512 * 4
        data = RAW.read_bytes()
        # Verify skybox (top-left blue), cubes/floor contrast (non-flat rich image!)
        sky = (data[20 * 512 * 4 + 20 * 4], data[20 * 512 * 4 + 20 * 4 + 1], data[20 * 512 * 4 + 20 * 4 + 2])
        assert sky[2] > 100 and sky[2] > sky[0], f'skybox check failed: {sky}'
        uniq = len(set(data[i:i + 3] for i in range(0, len(data), 64)))
        assert uniq > 120, f'too few unique colors ({uniq})'
        out_png = EVID / 'd6_gl33_engine.png'
        _write_png(out_png, 512, 512, data)
        RAW.unlink()
        print(f'[PASS] Gate D6 COMPLETE (OpenGL 4.2 Core drop-in: sky={sky}, unique_colors={uniq}, {out_png.name})')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=3)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    main()

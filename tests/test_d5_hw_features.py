#!/usr/bin/env python3
"""Gate D5 Live Test: Advanced 0x9197 Hardware (DXT1/5, Mipmaps, Cubemaps, MRT 4x, Z24S8 Stencil, Shadow + MSAA 4x)."""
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
SOCK = '/tmp/fermi_d5_test.sock'
RAW = Path('/tmp/fermi_d5_showcase.rgba')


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
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start'
        r = subprocess.run([str(DIST / 'd5_hw_features_test'), SOCK, str(RAW)], capture_output=True, text=True, timeout=15)
        print(r.stdout.strip())
        if r.stderr:
            print(r.stderr.strip())
        assert r.returncode == 0, f'd5_hw_features_test failed ({r.returncode})'
        assert RAW.exists() and RAW.stat().st_size == 512 * 512 * 4, 'missing D5 showcase output'
        out_png = EVID / 'd5_msaa_cubemap_shadow.png'
        _write_png(out_png, 512, 512, RAW.read_bytes())
        RAW.unlink()
        print(f'[PASS] Gate D5 COMPLETE (5/5 advanced 0x9197 HW features verified live + {out_png.name})')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=3)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    main()

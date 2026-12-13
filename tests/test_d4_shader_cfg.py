#!/usr/bin/env python3
"""Gate D4 Live Test: Shader Compiler v4 (Real sm_21 CFG SSY/PBK/BRA/BRK/KIL, Bitops, dFdx/dFdy, SPIR-V CFG)."""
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
SOCK = '/tmp/fermi_d4_test.sock'
RAW = Path('/tmp/fermi_d4_raymarch.rgba')


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h - 1, -1, -1))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(rows, 6)) + chunk(b'IEND', b'')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def main() -> None:
    if os.path.exists(SOCK):
        os.unlink(SOCK)
    if RAW.exists():
        RAW.unlink()
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if os.path.exists(SOCK):
                break
            time.sleep(0.05)
        assert os.path.exists(SOCK), 'fermi-daemon failed to start'
        r = subprocess.run([str(DIST / 'd4_shader_cfg_test'), SOCK, str(RAW)], capture_output=True, text=True, timeout=12)
        print(r.stdout.strip())
        if r.stderr:
            print(r.stderr.strip())
        assert r.returncode == 0, f'd4_shader_cfg_test failed ({r.returncode})'
        assert RAW.exists() and RAW.stat().st_size == 256 * 256 * 4, 'missing raymarch output'
        out_png = EVID / 'd4_raymarch_cfg.png'
        _write_png(out_png, 256, 256, RAW.read_bytes())
        RAW.unlink()
        print(f'[PASS] Gate D4 COMPLETE (5/5 CFG/KIL/Bitops/dFdx/SPIR-V shaders verified + {out_png.name})')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            daemon.wait(timeout=4)
        except subprocess.TimeoutExpired:
            daemon.kill()
        if os.path.exists(SOCK):
            os.unlink(SOCK)


if __name__ == '__main__':
    main()

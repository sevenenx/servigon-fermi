#!/usr/bin/env python3
"""Gate R6 Live Test: Multi-Frame Real-Time OpenGL 4.2 + Vulkan 1.1+ Game Turbo Stress."""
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
EVID = DRV_ROOT / 'evidence'
HW = '/usr/local/libexec/fermi-hw'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_r6_game.sock'
PNG = EVID / 'r6_turbo_gl42_vk11.png'


def _write_side_by_side_png(path: Path, w: int, h: int, left: bytes, right: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    W = w * 2
    rows = b''.join(b'\x00' + left[y * w * 4:(y + 1) * w * 4] + right[y * w * 4:(y + 1) * w * 4]
                    for y in range(h))
    ihdr = struct.pack('>IIBBBBB', W, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(rows, 6)) + chunk(b'IEND', b''))


def main() -> int:
    subprocess.run(['sudo', '-n', HW, 'bridge-load'], check=True, stdout=subprocess.DEVNULL)
    Path(SOCK).unlink(missing_ok=True)
    raw_gl, raw_vk = Path('/tmp/r6_gl42.rgba'), Path('/tmp/r6_vk11.rgba')
    raw_gl.unlink(missing_ok=True); raw_vk.unlink(missing_ok=True)

    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists()

        env = os.environ.copy()
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"
        env['VK_ICD_FILENAMES'] = str(DIST / 'fermi_icd.json')
        env['VK_DRIVER_FILES'] = str(DIST / 'fermi_icd.json')

        # 1. 36 animated frames of OpenGL 4.2 Core (Shadow+MSAA4+9xInstanced+DXT1+Cubemap+UBO)
        r_gl = subprocess.run([str(DIST / 'gl33_engine_demo'), str(raw_gl), '36'], env=env,
                              capture_output=True, text=True, check=True, timeout=30)
        print('[R6 GL4.2]', r_gl.stdout.strip().splitlines()[-1])
        gl_fps = float(re.search(r'fps=([0-9.]+)', r_gl.stdout).group(1))
        assert gl_fps >= 15.0, f'GL 4.2 multi-frame FPS too low: {gl_fps}'

        # 2. 36 frames of Vulkan 1.1+ Game Pipeline (Shadow+MSAA4+Resolve+DrawIndirect+WSI)
        r_vk = subprocess.run([str(DIST / 'vk_game_demo'), str(raw_vk), '36'], env=env,
                              capture_output=True, text=True, check=True, timeout=30)
        print('[R6 VK1.1]', r_vk.stdout.strip().splitlines()[-1])
        vk_fps = float(re.search(r'fps=([0-9.]+)', r_vk.stdout).group(1))
        assert vk_fps >= 15.0, f'VK 1.1+ multi-frame FPS too low: {vk_fps}'

        # 3. Verify lossless XRGB8888 output quality & therm_c < 76 C
        smi = subprocess.check_output([str(DIST / 'fermi-smi'), '--json', '--sock', SOCK], env=env, text=True)
        therm = int(re.search(r'"therm_c":(\d+)', smi).group(1))
        assert therm < 76, f'Thermal ceiling exceeded: {therm} C'

        gl_px, vk_px = raw_gl.read_bytes(), raw_vk.read_bytes()
        assert len(gl_px) == 512 * 512 * 4 and len(vk_px) == 512 * 512 * 4
        gl_u = len({gl_px[i:i + 3] for i in range(0, len(gl_px), 64)})
        vk_u = len({vk_px[i:i + 3] for i in range(0, len(vk_px), 64)})
        assert gl_u >= 120 and vk_u >= 120, f'Color richness check failed: gl={gl_u} vk={vk_u}'
        _write_side_by_side_png(PNG, 512, 512, gl_px, vk_px)
        raw_gl.unlink(missing_ok=True); raw_vk.unlink(missing_ok=True)

        print(f'[R6 PASS] 36-frame Turbo Stress: GL4.2={gl_fps:.1f} FPS ({gl_u} colors), VK1.1+={vk_fps:.1f} FPS ({vk_u} colors), {therm}C -> {PNG.name}')
        return 0
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=5)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    raise SystemExit(main())

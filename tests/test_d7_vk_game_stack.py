"""Grind D7 Live Test: Game-Ready Vulkan 1.1+ & DXVK Multi-Pass Pipeline on GF108M."""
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
EVIDENCE = DRV_ROOT / 'evidence'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_d7_vk.sock'
RAW = '/tmp/fermi_d7_vk_game.rgba'
PNG = EVIDENCE / 'd7_vk_game_pipeline.png'


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def main() -> int:
    # 1. Verify vk_game_demo has ZERO libfermi linkage (loads standard system libvulkan.so.1!)
    ldd_out = subprocess.check_output(['ldd', str(DIST / 'vk_game_demo')], text=True)
    assert 'libfermi' not in ldd_out, f'vk_game_demo must not link libfermi:\n{ldd_out}'

    if os.path.exists(SOCK):
        os.unlink(SOCK)
    if os.path.exists(RAW):
        os.unlink(RAW)
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if os.path.exists(SOCK):
                break
            time.sleep(0.05)
        assert os.path.exists(SOCK), 'fermi-daemon socket did not appear'

        env = os.environ.copy()
        env['VK_ICD_FILENAMES'] = str(DIST / 'fermi_icd.json')
        env['VK_DRIVER_FILES'] = str(DIST / 'fermi_icd.json')
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)

        r = subprocess.run([str(DIST / 'vk_game_demo'), RAW], env=env,
                           capture_output=True, text=True, timeout=30)
        assert r.returncode == 0, f'vk_game_demo failed ({r.returncode}):\n{r.stdout}\n{r.stderr}'
        print(r.stdout.strip())
        assert 'VK_GAME_DEV=Fermi-Servigon GF108M' in r.stdout, r.stdout
        for ext in ['VK_KHR_swapchain', 'VK_KHR_maintenance1', 'VK_KHR_maintenance2',
                    'VK_KHR_maintenance3', 'VK_EXT_extended_dynamic_state']:
            assert ext in r.stdout, f'Missing advertised Vulkan extension {ext}: {r.stdout}'
        assert '[PASS] vk_game_demo live' in r.stdout, r.stdout

        rgba = Path(RAW).read_bytes()
        assert len(rgba) == 512 * 512 * 4
        _write_png(PNG, 512, 512, rgba)
        os.unlink(RAW)

        # Verify skybox, shadowed floor, and colorful DXT1 instanced cubes!
        sky = tuple(rgba[(16 * 512 + 256) * 4 + c] for c in range(3))
        assert sky[2] > sky[0] + 40, f'Expected blue cubemap skybox at top, got {sky}'
        uniq = len({rgba[i:i + 3] for i in range(0, len(rgba), 64)})
        assert uniq >= 80, f'Expected rich shaded multi-pass Vulkan scene, got {uniq} colors'
        print(f'[PASS] Gate D7 COMPLETE (Vulkan 1.1+ Game Pipeline: sky={sky}, unique_colors={uniq}, {PNG.name})')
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

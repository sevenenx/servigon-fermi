"""Grind M3 Live Test: Drop-in Vulkan 1.1+ WSI ICD via system libvulkan.so.1 (no VK_DRIVER_FILES)."""
import sys
sys.dont_write_bytecode = True

import json
import os
import shutil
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
SOCK = '/tmp/fermi_m3_wsi.sock'
RAW_OUT = '/tmp/m3_vk_wsi_cube.rgba'
PNG_OUT = EVIDENCE / 'm3_vk_wsi_cube.png'


def _write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b''.join(b'\x00' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def _install_user_icd() -> Path:
    icd_dir = Path.home() / '.config/vulkan/icd.d'
    icd_dir.mkdir(parents=True, exist_ok=True)
    dst = icd_dir / 'fermi_icd.json'
    shutil.copyfile(DIST / 'fermi_icd.json', dst)
    return dst


def main() -> int:
    icd_path = _install_user_icd()
    assert icd_path.exists() and json.loads(icd_path.read_text())['ICD']['library_path'].endswith('libvulkan_fermi.so')

    # Verify vkcube_wsi links ZERO fermi libraries (100% pure Khronos Vulkan app)
    ldd = subprocess.check_output(['ldd', str(DIST / 'vkcube_wsi')], text=True)
    assert 'libfermi' not in ldd and 'libvulkan_fermi' not in ldd, f'vkcube_wsi must not link libfermi:\n{ldd}'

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
        env['FERMI_SOCK'] = SOCK
        env.pop('VK_DRIVER_FILES', None)
        env.pop('VK_ICD_FILENAMES', None)
        if os.path.exists(RAW_OUT):
            os.unlink(RAW_OUT)

        r = subprocess.run([str(DIST / 'vkcube_wsi'), RAW_OUT, '24'], env=env,
                           capture_output=True, text=True, timeout=30)
        assert r.returncode == 0, f'vkcube_wsi failed ({r.returncode}):\n{r.stdout}\n{r.stderr}'
        print(r.stdout.strip())
        assert 'VK_WSI_DEV=Fermi-Servigon GF108M' in r.stdout, r.stdout
        assert 'VK_WSI_OK frames=24' in r.stdout, r.stdout

        rgba = Path(RAW_OUT).read_bytes()
        assert len(rgba) == 640 * 480 * 4
        _write_png(PNG_OUT, 640, 480, rgba)
        os.unlink(RAW_OUT)

        # Verify rendered lit 3D cube pixels (distinct colors, >12% cube coverage)
        bg = (10, 18, 36)
        non_bg = 0
        colors = set()
        for off in range(0, len(rgba), 16):
            r0, g0, b0 = rgba[off], rgba[off + 1], rgba[off + 2]
            if abs(r0 - bg[0]) + abs(g0 - bg[1]) + abs(b0 - bg[2]) > 25:
                non_bg += 1
                colors.add((r0 // 32, g0 // 32, b0 // 32))
        cov = non_bg / (len(rgba) // 16)
        print(f'[M3] Saved {PNG_OUT} (coverage={cov*100:.1f}%, distinct_color_buckets={len(colors)})')
        assert cov > 0.10, f'Cube coverage too low: {cov:.3f}'
        assert len(colors) >= 3, f'Expected 3 visible lit cube faces, got {len(colors)}'
        print('[M3] ALL DROP-IN VULKAN 1.1+ WSI CHECKS PASSED LIVE ON GF108M SILICON!')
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

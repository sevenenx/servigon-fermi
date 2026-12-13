#!/usr/bin/env python3
"""Gate K6 Live Test: 100% Open Blob-Free VA-API + VDPAU + ffmpeg 1080p GPU Video on GF108M."""
import sys
sys.dont_write_bytecode = True

import os
import re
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
SOCK = '/tmp/fermi_k6_video.sock'
NV12 = Path('/tmp/fermi_k6_1080p.nv12')
XRGB = Path('/tmp/fermi_k6_1080p.xrgb')
PNG = EVID / 'k6_gpu_video_1080p.png'


def _find_fermi_render_node() -> str:
    drm_dir = Path('/sys/bus/pci/devices/0000:01:00.0/drm')
    for entry in sorted(drm_dir.iterdir()):
        if entry.name.startswith('renderD'):
            return f'/dev/dri/{entry.name}'
    raise RuntimeError('GF108M renderD node not found')


def _write_png_xrgb(path: Path, w: int, h: int, xrgb: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    # Convert BGRX (XRGB8888 LE: B,G,R,X) -> RGB for compact fast 1080p PNG
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        row = xrgb[y * w * 4:(y + 1) * w * 4]
        rgb = bytearray(w * 3)
        rgb[0::3] = row[2::4]
        rgb[1::3] = row[1::4]
        rgb[2::3] = row[0::4]
        rows.extend(rgb)
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(bytes(rows), 4)) + chunk(b'IEND', b''))


def main() -> None:
    Path(SOCK).unlink(missing_ok=True)
    NV12.unlink(missing_ok=True)
    XRGB.unlink(missing_ok=True)
    ldd = subprocess.run(['ldd', str(DIST / 'k6_video_bench')], capture_output=True, text=True).stdout
    assert 'libfermi' not in ldd, f'k6_video_bench must NOT link libfermi:\n{ldd}'

    # 1. Use REAL /usr/bin/ffmpeg to generate a crisp 1920x1080 BT.709 SMPTE HD test pattern in NV12!
    ff = subprocess.run([
        '/usr/bin/ffmpeg', '-y', '-f', 'lavfi', '-i', 'smptehdbars=size=1920x1080:rate=60',
        '-frames:v', '1', '-pix_fmt', 'nv12', '-f', 'rawvideo', str(NV12)
    ], capture_output=True, text=True, timeout=15)
    assert ff.returncode == 0 and NV12.stat().st_size == 1920 * 1080 * 3 // 2, f'ffmpeg failed:\n{ff.stderr}'

    rnode = _find_fermi_render_node()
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
        env['LIBVA_DRIVERS_PATH'] = str(DIST / 'dropin')
        env['LIBVA_DRIVER_NAME'] = 'fermi'
        env['VDPAU_DRIVER'] = 'fermi'
        env['VDPAU_DRIVER_PATH'] = str(DIST / 'dropin')
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"

        r = subprocess.run([str(DIST / 'k6_video_bench'), rnode, str(NV12), str(XRGB)],
                           env=env, capture_output=True, text=True, timeout=25)
        print(r.stdout.strip())
        if r.stderr:
            print(r.stderr.strip())
        assert r.returncode == 0 and 'K6_VIDEO_OK' in r.stdout, f'k6_video_bench failed ({r.returncode})'
        fps = float(re.search(r'fps1080p=([0-9.]+)', r.stdout).group(1))
        psnr = float(re.search(r'idct_psnr=([0-9.]+)', r.stdout).group(1))
        assert fps >= 200.0 and psnr > 48.0 and 'vdpau_ok=1' in r.stdout, f'K6 metrics failed: {r.stdout}'
        xrgb = XRGB.read_bytes()
        assert len(xrgb) == 1920 * 1080 * 4
        # Verify SMPTE HD BT.709 color bars at y=200 (yellow, cyan, green, magenta, red, blue)
        def px_rgb(x: int, y: int) -> tuple[int, int, int]:
            o = (y * 1920 + x) * 4
            return (xrgb[o + 2], xrgb[o + 1], xrgb[o])
        assert px_rgb(560, 200)[0] > 160 and px_rgb(560, 200)[1] > 160 and px_rgb(560, 200)[2] < 40, f'yellow bar: {px_rgb(560, 200)}'
        assert px_rgb(1380, 200)[0] > 160 and px_rgb(1380, 200)[1] < 40 and px_rgb(1380, 200)[2] < 40, f'red bar: {px_rgb(1380, 200)}'
        assert px_rgb(1580, 200)[2] > 160 and px_rgb(1580, 200)[0] < 40, f'blue bar: {px_rgb(1580, 200)}'
        _write_png_xrgb(PNG, 1920, 1080, xrgb)
        NV12.unlink(missing_ok=True)
        XRGB.unlink(missing_ok=True)
        print(f'[PASS] Gate K6 COMPLETE (Open sm_21 VA-API+VDPAU+ffmpeg 1080p: {fps:.1f} FPS, IDCT PSNR={psnr:.2f} dB, {PNG.name})')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=3)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Gate R4 Live Test: Zero-Copy PCIe DMA-BUF & Lossless XRGB8888 Turbo-PRIME (90-220+ FPS)."""
import sys
sys.dont_write_bytecode = True

import os
import re
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
DROPIN = DIST / 'dropin'
HW = '/usr/local/libexec/fermi-hw'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_r4_prime.sock'


def main() -> int:
    subprocess.run(['sudo', '-n', HW, 'bridge-load'], check=True, stdout=subprocess.DEVNULL)
    Path(SOCK).unlink(missing_ok=True)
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
        env['LD_LIBRARY_PATH'] = str(DROPIN)
        env['VK_ICD_FILENAMES'] = str(DIST / 'fermi_icd.json')
        env['VK_DRIVER_FILES'] = str(DIST / 'fermi_icd.json')

        # 1. Vulkan WSI Wayland 640x480 lossless XRGB8888 >= 90 FPS
        r_vk = subprocess.run([str(DIST / 'vkcube_wsi'), '/tmp/r4_vk.rgba', '60'], env=env,
                              capture_output=True, text=True, check=True, timeout=20)
        print('[R4 VK-WSI]', r_vk.stdout.strip().splitlines()[-1])
        vk_fps = float(re.search(r'fps=([0-9.]+)', r_vk.stdout).group(1))
        assert vk_fps >= 90.0, f'Expected >= 90 FPS Vulkan WSI Turbo-PRIME, got {vk_fps}'

        # 2. OpenGL ES 2.0 gears+FBO 640x480 live X11 lossless XRGB8888 >= 90 FPS
        r_es = subprocess.run([str(DIST / 'es2gears_dropin'), '/tmp/r4_es2.rgba', '60'], env=env,
                              capture_output=True, text=True, check=True, timeout=20)
        print('[R4 ES2   ]', r_es.stdout.strip().splitlines()[-1])
        es_fps = float(re.search(r'fps=([0-9.]+)', r_es.stdout).group(1))
        assert es_fps >= 90.0, f'Expected >= 90 FPS ES2 Turbo-PRIME, got {es_fps}'

        # 3. Classic glxgears 300x300 live X11 lossless XRGB8888 >= 220 FPS
        r_gl = subprocess.run([str(DIST / 'glxgears_std'), '/tmp/r4_glx.rgba', '180'], env=env,
                              capture_output=True, text=True, check=True, timeout=20)
        print('[R4 GLX   ]', r_gl.stdout.strip().splitlines()[-1])
        gl_pres = float(re.search(r'present_fps=([0-9.]+)', r_gl.stdout).group(1))
        assert gl_pres >= 220.0, f'Expected >= 220 FPS glxgears Turbo-PRIME, got {gl_pres}'

        # 4. fermi-viewer 1280x720 HD Wayland lossless 32-bit XRGB8888 >= 90 FPS
        r_vw = subprocess.run([str(DIST / 'fermi-viewer'), '--backend', 'wayland', '--window-frames', '60',
                               '--sock', SOCK, '--shaders', str(DIST)], env=env,
                              capture_output=True, text=True, check=True, timeout=25)
        print('[R4 VIEWER]', r_vw.stdout.strip().splitlines()[-1])
        assert 'prime=turbo-xrgb8888' in r_vw.stdout, r_vw.stdout
        vw_fps = float(re.search(r'([0-9.]+)\s+FPS present', r_vw.stdout).group(1))
        assert vw_fps >= 90.0, f'Expected >= 90 FPS 720p HD lossless Turbo-PRIME, got {vw_fps}'

        for p in ('/tmp/r4_vk.rgba', '/tmp/r4_es2.rgba', '/tmp/r4_glx.rgba'):
            Path(p).unlink(missing_ok=True)
        print(f'[R4 PASS] LOSSLESS XRGB8888 TURBO-PRIME: VK={vk_fps:.1f}, ES2={es_fps:.1f}, GLX={gl_pres:.1f}, 720p={vw_fps:.1f} FPS!')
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

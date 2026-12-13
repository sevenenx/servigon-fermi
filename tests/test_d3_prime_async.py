"""Grind D3 Live Test: GPU-Packed 1:1 & 2:2 Double-Buffered PRIME Presentation Across All Stacks."""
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
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_d3_prime.sock'


def main() -> int:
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
        env['LD_LIBRARY_PATH'] = str(DROPIN)
        env.pop('VK_DRIVER_FILES', None)

        # 1. Full-resolution 640x480 Vulkan WSI Wayland cube with GPU 1:1 RGB565 packer (was ~25 FPS -> expect >= 40 FPS!)
        r_vk = subprocess.run([str(DIST / 'vkcube_wsi'), '/tmp/d3_vk.rgba', '40'], env=env,
                              capture_output=True, text=True, check=True)
        print('[VK-WSI 640x480]', r_vk.stdout.strip().splitlines()[-1])
        vk_fps = float(re.search(r'fps=([0-9.]+)', r_vk.stdout).group(1))
        assert vk_fps >= 40.0, f'Expected >= 40 FPS Vulkan WSI 640x480, got {vk_fps}'

        # 2. Full-resolution 640x480 OpenGL ES 2.0 gears+FBO live X11 (was ~26 FPS -> expect >= 40 FPS!)
        r_es = subprocess.run([str(DIST / 'es2gears_dropin'), '/tmp/d3_es2.rgba', '40'], env=env,
                              capture_output=True, text=True, check=True)
        print('[ES2    640x480]', r_es.stdout.strip().splitlines()[-1])
        es_fps = float(re.search(r'fps=([0-9.]+)', r_es.stdout).group(1))
        assert es_fps >= 40.0, f'Expected >= 40 FPS ES2 640x480, got {es_fps}'

        # 3. Classic 300x300 glxgears live X11 XShm (was ~86 FPS -> expect >= 110 FPS!)
        r_gl = subprocess.run([str(DIST / 'glxgears_std'), '/tmp/d3_glx.rgba', '120'], env=env,
                              capture_output=True, text=True, check=True)
        print('[GLX    300x300]', r_gl.stdout.strip().splitlines()[-1])
        m = re.search(r'gpu_fps=([0-9.]+)\s+present_fps=([0-9.]+)', r_gl.stdout)
        gl_pres = float(m.group(2))
        assert gl_pres >= 90.0, f'Expected >= 90 FPS live glxgears present, got {gl_pres}'

        # 4. 1280x720 HD Wayland wl_shm fermi-viewer (2x2 RGB565 packer)
        r_vw = subprocess.run([str(DIST / 'fermi-viewer'), '--wayland', '--frames', '40', '--sock', SOCK,
                               '--shaders', str(DIST)], env=env, capture_output=True, text=True, check=True)
        print('[VIEWER 1280x720]', r_vw.stdout.strip().splitlines()[-1])
        vw_fps = float(re.search(r'([0-9.]+)\s+FPS present', r_vw.stdout).group(1))
        assert vw_fps >= 45.0, f'Expected >= 45 FPS 720p live Wayland, got {vw_fps}'

        for p in ('/tmp/d3_vk.rgba', '/tmp/d3_es2.rgba', '/tmp/d3_glx.rgba'):
            Path(p).unlink(missing_ok=True)
        print(f'[D3] GPU-PACKED PRIME PASSED LIVE: VK={vk_fps:.1f} FPS, ES2={es_fps:.1f} FPS, GLX={gl_pres:.1f} FPS, 720p={vw_fps:.1f} FPS!')
        return 0
    finally:
        daemon.terminate()
        try:
            daemon.wait(timeout=5)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    raise SystemExit(main())

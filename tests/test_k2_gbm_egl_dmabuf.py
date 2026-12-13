#!/usr/bin/env python3
"""Gate K2 Live Test: Drop-in libgbm.so.1 + EGL_PLATFORM_GBM_KHR + EGL_LINUX_DMA_BUF_EXT + Atomic KMS."""
import sys
sys.dont_write_bytecode = True

import os
import re
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
HW = '/usr/local/libexec/fermi-hw'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
PCI_DRM = Path('/sys/bus/pci/devices/0000:01:00.0/drm')
SOCK = '/tmp/fermi_k2_gbm.sock'


def main() -> int:
    subprocess.run(['sudo', '-n', HW, 'bridge-load'], check=True, stdout=subprocess.DEVNULL)
    cards = sorted(p.name for p in PCI_DRM.glob('card*'))
    assert cards, f'No GF108M DRM card under {PCI_DRM}'
    card = f'/dev/dri/{cards[0]}'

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
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"

        r = subprocess.run([str(DIST / 'k2_gbm_kmscube'), card], env=env,
                           capture_output=True, text=True, check=True, timeout=30)
        print('[K2 GBM]', r.stdout.strip())
        assert 'K2_GBM_OK' in r.stdout and 'backend=fermi' in r.stdout, r.stdout
        m = re.search(r'fps=([0-9.]+)', r.stdout)
        assert m, r.stdout
        fps = float(m.group(1))
        assert fps >= 100.0, f'Expected >= 100 FPS GBM+KMS zero-copy loop, got {fps:.1f}'

        print(f'[K2 PASS] libgbm.so.1 + EGL_PLATFORM_GBM + EGLImage DMA-BUF + Atomic KMS = {fps:.1f} FPS on {card}!')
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

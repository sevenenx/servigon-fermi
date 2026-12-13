"""Grind D2 Live Test: GF108M NV_PDISP EVO Core/Base/Cursor Scanout & HEAD0 Verification."""
import sys
sys.dont_write_bytecode = True

import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_d2_evo.sock'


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

        for mode_flag, exp in [([], 'mode=1280x720@74250kHz'), (['--1080p'], 'mode=1920x1080@148500kHz')]:
            r = subprocess.run([str(DIST / 'fermi-display'), '--sock', SOCK, '--evo-test', *mode_flag],
                               capture_output=True, text=True, check=True)
            print(r.stdout.strip())
            assert 'EVO_TEST_OK class=0x857d' in r.stdout and exp in r.stdout, r.stdout
            assert 'flips=2' in r.stdout, r.stdout

        # Verify zero VRAM leak after EVO scanout test & Intel i915 untouched
        smi = subprocess.run([str(DIST / 'fermi-smi'), '--sock', SOCK, '--json'],
                             capture_output=True, text=True, check=True).stdout
        assert '"vram_used_bytes":0' in smi.replace(' ', ''), smi
        i915 = subprocess.check_output(['lspci', '-k', '-s', '00:02.0'], text=True)
        assert 'Kernel driver in use: i915' in i915
        print('[D2] EVO CORE (0x857D) + BASE (0x857C) + CURSOR PIO (0x857A) + VRAM SCANOUT PASSED LIVE!')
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

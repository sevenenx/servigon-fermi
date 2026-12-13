#!/usr/bin/env python3
"""Gate K3 Live Test: Shader Compiler v5 (10 GLSL 4.50 & SPIR-V 1.3 Shaders Live on GF108M)."""
import sys
sys.dont_write_bytecode = True

import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
HW = '/usr/local/libexec/fermi-hw'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_k3_sc5.sock'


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
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"

        r = subprocess.run([str(DIST / 'k3_shader_v5_test')], env=env,
                           capture_output=True, text=True, check=True, timeout=30)
        print('[K3 SHADERS]', r.stdout.strip())
        assert 'K3_SHADER_V5_OK passed=10/10' in r.stdout, r.stdout
        print('[K3 PASS] Shader Compiler v5: 10/10 GLSL 4.50 + SPIR-V 1.3 + Compute/GS/TES shaders verified live on GF108M!')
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

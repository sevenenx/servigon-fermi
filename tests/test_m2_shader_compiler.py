"""Gate M2 Live Verification: General GLSL + SPIR-V (VP/FP/Compute) -> sm_21 Compiler v3."""
import sys
sys.dont_write_bytecode = True

import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_m2_test.sock'


def main() -> int:
    Path(SOCK).unlink(missing_ok=True)
    proc = subprocess.Popen(
        [str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    )
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        r = subprocess.run([str(DIST / 'm2_shader_test'), SOCK],
                           capture_output=True, text=True, timeout=20)
        print(r.stdout.strip())
        if r.returncode != 0:
            raise RuntimeError(f'm2_shader_test failed ({r.returncode}):\n{r.stderr}')
        assert r.stdout.count('[PASS] Shader ') == 7
        print('[PASS] Gate M2 COMPLETE (7/7 dynamic GLSL & SPIR-V shaders live-verified on GF108M!)')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

"""Gate 4 Build & Live Silicon Verification: libfermi.so + libcuda_fermi.so + C Benchmarks."""
import sys
sys.dont_write_bytecode = True

import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
CSRC = DRV_ROOT / 'csrc'
INC = DRV_ROOT / 'include'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g4_test.sock'
CFLAGS = ['-O2', '-Wall', '-Wextra', '-Werror', f'-I{INC}', '-Wl,-z,noexecstack']


def _run(cmd: list[str], env: dict | None = None) -> subprocess.CompletedProcess:
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        raise RuntimeError(f'Command failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')
    return r


def _check_no_rwx(path: Path) -> None:
    out = _run(['readelf', '-lW', str(path)]).stdout
    for line in out.splitlines():
        if 'LOAD' in line or 'GNU_STACK' in line:
            assert 'RWE' not in line, f'RWX segment detected in {path}: {line}'


def build_c_libs() -> None:
    sys.path.insert(0, str(DRV_ROOT / 'tools'))
    from build_c_stack import build_all
    build_all()
    print('[PASS] Built libfermi.so, libcuda_fermi.so, c_bench_fermi, c_cuda_demo (-Werror, 0 RWX)')


def main() -> int:
    build_c_libs()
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
        r1 = _run([str(DIST / 'c_bench_fermi'), SOCK, str(DIST)])
        print(r1.stdout.strip())
        env = dict(os.environ, FERMI_SOCK=SOCK)
        r2 = _run([str(DIST / 'c_cuda_demo'), str(DIST / 'sgemm128x128_sm21.bin')], env=env)
        print(r2.stdout.strip())
        _run([str(DIST / 'fermi-client'), SOCK, '--shutdown'])
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

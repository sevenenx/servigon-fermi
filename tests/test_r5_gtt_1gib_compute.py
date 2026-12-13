#!/usr/bin/env python3
"""Gate R5 Live Test: 1.0 GiB Unified VRAM+GTT (640 MiB Dataset), Vulkan MemType #1 & CUDA Pinned."""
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
SOCK = '/tmp/fermi_r5_1gib.sock'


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

        # 1. Verify fermi-smi reports 480 MiB VRAM + 512 MiB GTT + Ring-0 MSI/DMA
        smi = subprocess.check_output([str(DIST / 'fermi-smi'), '--sock', SOCK], env=env, text=True)
        print(smi.strip())
        assert 'Ring-0 MSI/DMA' in smi and '512.0 MiB' in smi and '992.0 MiB' in smi, smi

        # 2. Allocate & process 640 MiB dataset (> 512 MiB physical VRAM!) bit-exact on GF108M
        r640 = subprocess.run([str(DIST / 'fermi_turbo_bench'), '--r5-640m'], env=env,
                              capture_output=True, text=True, check=True, timeout=60)
        print('[R5 640M]', r640.stdout.strip())
        assert 'R5_640M_OK' in r640.stdout and 'total_mib=640' in r640.stdout

        # Wait briefly if back-to-back stress warmed GF108M near thermal guard (>= 70 C)
        for _ in range(15):
            sm2 = subprocess.check_output([str(DIST / 'fermi-smi'), '--sock', SOCK], env=env, text=True)
            tm = re.search(r'Temp:\s*(\d+)\s*C', sm2)
            if not tm or int(tm.group(1)) <= 69:
                break
            time.sleep(1.0)

        # 3. Verify Vulkan MemType #1 (512M GTT) + CUDA cuMemAllocHost pinned async SGEMM >= 136 GFLOPS
        rcv = subprocess.run([str(DIST / 'fermi_turbo_bench'), '--r5-cuda-vk'], env=env,
                             capture_output=True, text=True, check=True, timeout=45)
        print('[R5 CUDA+VK]', rcv.stdout.strip())
        m = re.search(r'gflops=([0-9.]+)', rcv.stdout)
        assert m, rcv.stdout
        gf = float(m.group(1))
        assert gf >= 136.0, f'Expected >= 136 GFLOPS FP32 SGEMM with CUDA pinned DMA, got {gf:.2f}'

        print(f'[R5 PASS] 1.0 GiB Unified VRAM+GTT (640 MiB live bit-exact!), Vulkan MemType#1 + CUDA pinned {gf:.2f} GFLOPS!')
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

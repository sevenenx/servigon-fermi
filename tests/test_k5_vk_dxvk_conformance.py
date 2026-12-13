#!/usr/bin/env python3
"""Gate K5 Live Test: DXVK / Proton / VKD3D-Grade Vulkan 1.1+ ICD (22 Exts, Compute+HDR+MSAA+Cache+Query)."""
import os
import re
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_k5_vk.sock'
RAW = Path('/tmp/fermi_k5_dxvk.rgba')


def main() -> None:
    Path(SOCK).unlink(missing_ok=True)
    RAW.unlink(missing_ok=True)
    ldd = subprocess.run(['ldd', str(DIST / 'k5_vk_dxvk_harness')], capture_output=True, text=True).stdout
    assert 'libfermi' not in ldd, f'k5_vk_dxvk_harness must NOT link libfermi:\n{ldd}'

    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start'
        env = os.environ.copy()
        env['VK_ICD_FILENAMES'] = str(DIST / 'fermi_icd.json')
        env['VK_DRIVER_FILES'] = str(DIST / 'fermi_icd.json')
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)

        r = subprocess.run([str(DIST / 'k5_vk_dxvk_harness'), str(RAW)], env=env, capture_output=True, text=True, timeout=25)
        print(r.stdout.strip())
        if r.stderr:
            print(r.stderr.strip())
        assert r.returncode == 0 and 'K5_DXVK_OK' in r.stdout, f'k5_vk_dxvk_harness failed ({r.returncode})'
        exts = int(re.search(r'exts=(\d+)', r.stdout).group(1))
        fps = float(re.search(r'fps=([0-9.]+)', r.stdout).group(1))
        dt_ns = int(re.search(r'dt_ns=(\d+)', r.stdout).group(1))
        assert exts >= 18 and fps >= 100.0 and dt_ns > 0, f'bad K5 metrics: {r.stdout}'
        assert RAW.exists() and RAW.stat().st_size == 512 * 512 * 4
        data = RAW.read_bytes()
        uniq = len({data[i:i + 3] for i in range(0, len(data), 64)})
        assert uniq >= 30, f'expected shaded HDR MSAA scene, got {uniq}'
        RAW.unlink(missing_ok=True)
        print(f'[PASS] Gate K5 COMPLETE (Vulkan 1.1+ DXVK: {exts} exts, {fps:.1f} FPS, dt_ns={dt_ns}, uniq={uniq})')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=3)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    main()

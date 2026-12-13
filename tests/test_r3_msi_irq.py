#!/usr/bin/env python3
"""Gate R3 Live Test: Hardware MSI Interrupts (< 50 us wakeup, < 5% wait CPU on 2048^2 SGEMM)."""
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
SOCK = '/tmp/fermi_r3_msi.sock'


def _proc_cpu_ticks(pid: int) -> int:
    parts = Path(f'/proc/{pid}/stat').read_text().split()
    return int(parts[13]) + int(parts[14])  # utime + stime ticks


def _proc_msi_count() -> int:
    tot = 0
    for line in Path('/proc/interrupts').read_text().splitlines():
        if 'fermi_bridge' in line:
            cols = line.split()
            for c in cols[1:]:
                if c.isdigit():
                    tot += int(c)
                else:
                    break
    return tot


def main() -> int:
    subprocess.run(['sudo', '-n', HW, 'bridge-load'], check=True, stdout=subprocess.DEVNULL)
    assert Path('/dev/fermi0').exists()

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

        clk_tck = os.sysconf(os.sysconf_names['SC_CLK_TCK'])
        msi0 = _proc_msi_count()
        cpu0 = _proc_cpu_ticks(daemon.pid)
        t0 = time.monotonic()
        r = subprocess.run([str(DIST / 'fermi_turbo_bench'), '--r3-msi'], env=env,
                           capture_output=True, text=True, timeout=30, check=True)
        dt = time.monotonic() - t0
        cpu1 = _proc_cpu_ticks(daemon.pid)
        msi1 = _proc_msi_count()

        out = r.stdout.strip()
        print('[R3 MSI]', out)
        m = re.search(r'delta=(\d+)\s+wall_ms=([0-9.]+)\s+gpu_ms=([0-9.]+)\s+hw_wake_us=(\d+)', out)
        assert m, out
        delta_ioctl, wall_ms, gpu_ms, wake_us = int(m.group(1)), float(m.group(2)), float(m.group(3)), int(m.group(4))
        delta_proc = msi1 - msi0
        daemon_cpu_pct = 100.0 * ((cpu1 - cpu0) / clk_tck) / max(dt, 1e-3)
        print(f'[R3 CPU] /proc/interrupts fermi_bridge delta={delta_proc}, hw_msi_wakeup={wake_us} us, daemon_wait_cpu={daemon_cpu_pct:.2f}% over {dt:.3f}s')

        assert delta_ioctl >= 7 and delta_proc >= 7, f'Expected >= 7 hardware MSIs, got ioctl={delta_ioctl} proc={delta_proc}'
        assert wake_us < 50, f'Expected < 50 us HW MSI wakeup latency, got {wake_us} us'
        assert daemon_cpu_pct < 5.0, f'Expected < 5% wait CPU during 2048^2 SGEMM, got {daemon_cpu_pct:.2f}%'

        dmsg = subprocess.check_output(['sudo', '-n', HW, 'dmesg'], text=True)
        assert 'storm guard' not in dmsg and 'BUG:' not in dmsg and 'Oops:' not in dmsg
        print(f'[R3 PASS] Hardware MSI IRQs={delta_proc} (/proc/interrupts), HW wakeup={wake_us} us (<50 us), daemon CPU={daemon_cpu_pct:.2f}% (<5%), clean dmesg!')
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

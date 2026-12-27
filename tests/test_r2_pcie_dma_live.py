#!/usr/bin/env python3
"""Gate R2 Live Test: Ring-0 fermi_bridge.ko Activation, GF100_TARGET_SYS_SNOOP & PCIe 2.0 DMA."""
import sys
sys.dont_write_bytecode = True

import os
import re
import signal
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
HW = '/usr/local/libexec/fermi-hw'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_r2_dma.sock'


def _run(cmd, env=None, timeout=30):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=timeout)
    if r.returncode != 0:
        raise RuntimeError(f'CMD FAILED ({r.returncode}): {cmd}\n{r.stdout}\n{r.stderr}')
    return r.stdout


def main() -> int:
    # 1. Activate Ring-0 fermi_bridge.ko on 0000:01:00.0 (zero sudo via locked fermi-hw)
    _run(['sudo', '-n', HW, 'bridge-load'])
    assert Path('/dev/fermi0').exists(), '/dev/fermi0 missing after bridge-load'
    dmsg = _run(['sudo', '-n', HW, 'dmesg'])
    drv_link = Path('/sys/bus/pci/devices/0000:01:00.0/driver').resolve().name
    assert drv_link == 'fermi_bridge' or re.search(r'fermi_bridge v[345]\.\d+ ready', dmsg), \
        f'fermi_bridge not bound ({drv_link}):\n{dmsg}'
    for bad in ('BUG:', 'Oops:', 'WARNING:', 'Call Trace:'):
        assert bad not in dmsg, f'kernel warning in dmesg: {bad}'

    # Verify Intel i915 display is 100% untouched & nouveau not loaded
    lsmod = Path('/proc/modules').read_text()
    assert 'fermi_bridge ' in lsmod and 'nouveau ' not in lsmod
    assert 'i915 ' in lsmod

    Path(SOCK).unlink(missing_ok=True)
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start on fermi_bridge'

        env = os.environ.copy()
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"

        # 2. Live 32 MiB VRAM <-> Host PCIe 2.0 M2MF DMA benchmark & bit-exact hash
        out = _run([str(DIST / 'fermi_turbo_bench'), '--r2-dma'], env=env, timeout=30)
        print('[R2 DMA]', out.strip())
        m = re.search(r'h2d_mbs=([0-9.]+)\s+d2h_mbs=([0-9.]+)\s+bar1_mbs=([0-9.]+)\s+speedup=([0-9.]+)x', out)
        assert m, out
        h2d, d2h, bar1, spd = map(float, m.groups())
        assert h2d >= 2000.0 and d2h >= 2000.0, f'Expected >= 2000 MB/s PCIe DMA, got H2D={h2d} D2H={d2h}'
        assert spd >= 10.0, f'Expected >= 10x speedup vs BAR1 readback ({bar1} MB/s), got {spd}x'

        # 3. SIGKILL zero-leak test: allocate 64 MiB GTT, SIGKILL client, verify 0 bytes leaked!
        cli = subprocess.Popen([str(DIST / 'fermi_turbo_bench'), '--r2-sigkill'], env=env,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        line = cli.stdout.readline().strip()
        assert line.startswith('SIGKILL_READY'), f'unexpected sigkill helper output: {line}'
        smi_mid = _run([str(DIST / 'fermi-smi'), '--json', '--sock', SOCK], env=env)
        assert '"gtt_used_bytes":67108864' in smi_mid, smi_mid
        cli.send_signal(signal.SIGKILL)
        cli.wait(timeout=5)
        time.sleep(0.25)
        smi_end = _run([str(DIST / 'fermi-smi'), '--json', '--sock', SOCK], env=env)
        assert '"gtt_used_bytes":0' in smi_end, f'GTT leaked after SIGKILL: {smi_end}'

        # Clean dmesg re-check
        dmsg2 = _run(['sudo', '-n', HW, 'dmesg'])
        for bad in ('BUG:', 'Oops:', 'WARNING:', 'Call Trace:'):
            assert bad not in dmsg2, f'kernel warning after DMA/SIGKILL: {bad}'

        print(f'[R2 PASS] PCIe 2.0 DMA H2D={h2d:.1f} MB/s D2H={d2h:.1f} MB/s ({spd:.1f}x vs BAR1), SIGKILL 0-leak, clean dmesg!')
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

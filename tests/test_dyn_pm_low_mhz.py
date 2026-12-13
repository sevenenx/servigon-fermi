#!/usr/bin/env python3
"""Live Verification: Dynamic 3-Stage PowerMizer (17 MHz DEEP_IDLE <-> 540 MHz <-> 1575 MHz)."""
import sys
sys.dont_write_bytecode = True

import json
import mmap
import os
import struct
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_dyn_pm.sock'


def _read_hw_state() -> tuple[int, int, int]:
    """Read OUT_DIV_GPC[5:0], 5-bit sensed VID, and temp (STRICT_RO, 0 writes)."""
    fd = os.open(BAR0, os.O_RDONLY)
    mm = mmap.mmap(fd, 0x200000, mmap.MAP_SHARED, mmap.PROT_READ, offset=0)
    try:
        div_gpc = struct.unpack_from('<I', mm, 0x137250)[0] & 0x3F
        vr = struct.unpack_from('<I', mm, 0x00E280)[0]
        vid = ((vr >> 2) & 1) | (((vr >> 6) & 1) << 1) | (((vr >> 10) & 1) << 2) | (((vr >> 18) & 1) << 3) | (((vr >> 26) & 1) << 4)
        temp = struct.unpack_from('<I', mm, 0x020400)[0] & 0x1FF
        return div_gpc, vid, temp
    finally:
        mm.close()
        os.close(fd)


def _smi(sock: str) -> dict:
    out = subprocess.check_output([str(DIST / 'fermi-smi'), '--sock', sock, '--json'], text=True, timeout=5)
    return json.loads(out)


def main() -> None:
    Path(SOCK).unlink(missing_ok=True)
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start'

        # 1. Initial state: 540 MHz BALANCED
        s0 = _smi(SOCK)
        assert s0['mhz'] == 540 and s0['pm'] == 'AUTO(IDLE)', f'Expected 540 MHz at start: {s0}'
        print(f"[PM 1/5] Start: {s0['mhz']} MHz ({s0['pm']}), temp={s0['therm_c']} C")

        # 2. Idle 2.4s -> auto-downclock to 17 MHz DEEP_IDLE @ VID=26 (0.8375 V)!
        time.sleep(2.4)
        s1 = _smi(SOCK)
        dg, vid, tc = _read_hw_state()
        assert s1['mhz'] == 17 and s1['pm'] == 'AUTO(17MHz)', f'Expected 17 MHz deep idle: {s1}'
        assert dg == 62 and vid == 26, f'HW mismatch at deep idle: div={dg} vid={vid}'
        print(subprocess.check_output([str(DIST / 'fermi-smi'), '--sock', SOCK], text=True).strip())
        print(f"[PM 2/5] Auto Deep Idle verified: {s1['mhz']} MHz (HW div={dg}, VID={vid} = 0.8375 V, temp={tc} C)")

        # 3. Auto-wake burst workload straight from 17 MHz -> AUTO(P0) 1575 MHz (126+ GFLOPS!)
        env = os.environ.copy()
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"
        r = subprocess.run([str(DIST / 'c_cuda_demo'), str(DIST / 'sgemm128x128_sm21.bin')], env=env, capture_output=True, text=True, timeout=20)
        assert r.returncode == 0, f'c_cuda_demo failed:\n{r.stdout}\n{r.stderr}'
        print(f"[PM 3/5] Auto-wake 17 -> 1575 MHz burst: {r.stdout.strip().splitlines()[-1]}")
        s2 = _smi(SOCK)
        assert s2['mhz'] == 1575 and s2['pm'] == 'AUTO(P0)', f'Expected AUTO(P0) 1575 MHz after burst: {s2}'

        # 4. Wait 1.9s -> Stage-1 downclock 1575 -> 540 MHz
        time.sleep(1.9)
        s3 = _smi(SOCK)
        assert s3['mhz'] == 540 and s3['pm'] == 'AUTO(IDLE)', f'Expected 540 MHz stage-1 downclock: {s3}'
        print(f"[PM 4/5] Stage-1 downclock (1.9s): {s3['mhz']} MHz ({s3['pm']}), temp={s3['therm_c']} C")

        # 5. Wait +2.4s -> Stage-2 downclock 540 -> 17 MHz DEEP_IDLE @ 0.8375 V
        time.sleep(2.4)
        s4 = _smi(SOCK)
        dg2, vid2, tc2 = _read_hw_state()
        assert s4['mhz'] == 17 and dg2 == 62 and vid2 == 26, f'Expected 17 MHz stage-2 downclock: {s4}, div={dg2}, vid={vid2}'
        print(f"[PM 5/5] Stage-2 downclock (+2.4s): {s4['mhz']} MHz (HW div={dg2}, VID={vid2} = 0.8375 V, temp={tc2} C)")
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=5)
        try:
            daemon.wait(timeout=4)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)

    # Verify daemon parks GF108M at 17 MHz / 0.8375 V even after clean shutdown!
    dg3, vid3, tc3 = _read_hw_state()
    assert dg3 == 62 and vid3 == 26, f'Expected 17 MHz parked after shutdown: div={dg3}, vid={vid3}'
    print(f"[PASS] Dynamic 3-Stage PowerMizer VERIFIED (17 MHz @ 0.8375V <-> 540 MHz <-> 1575 MHz, parked temp={tc3} C)")


if __name__ == '__main__':
    main()

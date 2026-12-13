"""Grind D1 Live Test: VBIOS DCB 4.0 Parser, NV_PDISP Allowlist Security, I2C/DP-AUX Probe."""
import sys
sys.dont_write_bytecode = True

import ctypes
import json
import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_d1_disp.sock'


def main() -> int:
    Path(SOCK).unlink(missing_ok=True)
    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon socket missing'

        # 1. Verify strict display MMIO allowlist in fermi-daemon (protects i915 LVDS SOR0 & non-display regs!)
        lib = ctypes.CDLL(str(DIST / 'libfermi.so'))
        lib.fermi_open.restype = ctypes.c_void_p
        gpu = ctypes.c_void_p(lib.fermi_open(SOCK.encode()))
        assert gpu.value
        v = ctypes.c_uint32(0)
        assert lib.fermi_disp_rd32(gpu, 0x000000, ctypes.byref(v)) == -13, 'Non-display read must return -EACCES'
        assert lib.fermi_disp_wr32(gpu, 0x61C004, 0) == -13, 'LVDS SOR0 write must be blocked with -EACCES!'
        assert lib.fermi_disp_wr32(gpu, 0x61A004, 0) == -13, 'VGA DAC write must be blocked with -EACCES!'
        assert lib.fermi_disp_rd32(gpu, 0x610000, ctypes.byref(v)) == 0 and (v.value >> 16) == 0x857D
        lib.fermi_close(gpu)
        print(f'[PASS] Display MMIO allowlist enforced (-EACCES on non-display & i915-muxed SOR0/DAC; PDISP_CAP=0x{v.value:08x})')

        # 2. Run fermi-display human + JSON live probe against real ThinkPad T530 VBIOS + GF108M silicon
        txt = subprocess.run([str(DIST / 'fermi-display'), '--sock', SOCK], capture_output=True, text=True, check=True).stdout
        print(txt.strip())
        js = json.loads(subprocess.run([str(DIST / 'fermi-display'), '--sock', SOCK, '--json'],
                                       capture_output=True, text=True, check=True).stdout)
        assert js['evo_class'] == '0x857d' and js['dcb_ver'] == '0x40', js
        assert len(js['connectors']) == 5 and len(js['outputs']) == 8, js
        dp_conns = [c for c in js['connectors'] if c['type'] == 'DP/mDP']
        assert len(dp_conns) == 3, f'Expected 3 GF108M DP/mDP connectors on T530, got {dp_conns}'
        assert len(js['dp_aux']) == 3

        # 3. Verify Intel i915 untouched
        i915 = subprocess.check_output(['lspci', '-k', '-s', '00:02.0'], text=True)
        assert 'Kernel driver in use: i915' in i915
        print('[D1] VBIOS DCB 4.0 + NV_PDISP + DP-AUX EDID + i915 PROTECTION PASSED LIVE ON GF108M!')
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

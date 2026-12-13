"""Gate M1 Live Verification: Multi-Client fermi-daemon v2, SIGKILL Reap, fermi-smi & systemd --user."""
import sys
sys.dont_write_bytecode = True

import json
import os
import signal
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_m1_test.sock'
UNIT_DIR = Path.home() / '.config/systemd/user'
UNIT_PATH = UNIT_DIR / 'fermi-daemon.service'


def _wait_sock(path: Path, timeout: float = 5.0) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if path.exists():
            return
        time.sleep(0.05)
    raise TimeoutError(f'Socket never appeared: {path}')


def _smi(sock: str) -> dict:
    r = subprocess.run([str(DIST / 'fermi-smi'), '--sock', sock, '--json'],
                       capture_output=True, text=True, check=True)
    return json.loads(r.stdout)


def test_multiclient_and_sigkill_reap() -> None:
    Path(SOCK).unlink(missing_ok=True)
    proc = subprocess.Popen(
        [str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    )
    try:
        _wait_sock(Path(SOCK))
        s0 = _smi(SOCK)
        assert s0['vram_used_bytes'] == 0 and s0['vram_total_bytes'] == 480 * 1024 * 1024
        assert s0['pm'].startswith('AUTO') and s0['mhz'] == 540, s0
        print(f'[PASS] fermi-daemon v2 idle auto-PM verified: {s0["mhz"]} MHz, {s0["pm"]}, {s0["therm_c"]}C')

        # 1. Spawn a sacrificial client that holds 64 MiB BAR1 + 32 MiB Upper + code, then SIGKILL it!
        holder_code = f'''
import ctypes, time
lib = ctypes.CDLL("{DIST / 'libfermi.so'}")
lib.fermi_open.restype = ctypes.c_void_p
lib.fermi_alloc.restype = ctypes.c_uint64
g = ctypes.c_void_p(lib.fermi_open(b"{SOCK}"))
v1 = lib.fermi_alloc(g, ctypes.c_size_t(64*1024*1024), ctypes.c_size_t(4096), 0)
v2 = lib.fermi_alloc(g, ctypes.c_size_t(32*1024*1024), ctypes.c_size_t(4096), 1)
k = ctypes.c_uint32(0)
lib.fermi_load_kernel_file(g, b"{DIST / 'hello_sm21.bin'}", ctypes.byref(k))
assert v1 >= 0x28000000 and v2 >= 0x38000000
print(f"HOLDING {{v1:#x}} {{v2:#x}} {{k.value:#x}}", flush=True)
time.sleep(30)
'''
        holder = subprocess.Popen(['python3', '-B', '-c', holder_code],
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        line = holder.stdout.readline().strip()
        assert line.startswith('HOLDING '), f'Holder failed: {line} {holder.stderr.read()}'

        # 2. While holder holds 96 MiB, run 2 OTHER simultaneous clients (Compute + 3D + fermi-smi)!
        env = dict(os.environ, FERMI_SOCK=SOCK, FERMI_SHADER_DIR=str(DIST))
        p_comp = subprocess.Popen([str(DIST / 'c_cuda_demo'), str(DIST / 'sgemm128x128_sm21.bin')],
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, env=env)
        p_3d = subprocess.Popen([str(DIST / 'fermi-viewer'), '--sock', SOCK, '--shaders', str(DIST),
                                 '--width', '640', '--height', '480', '--headless-frames', '20'],
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, env=env)
        s_mid = _smi(SOCK)
        assert s_mid['vram_used_bytes'] >= 96 * 1024 * 1024, f'Expected >=96 MiB used: {s_mid}'
        assert s_mid['clients'] >= 2, f'Expected multi-client count >= 2: {s_mid}'

        out_c, err_c = p_comp.communicate(timeout=15)
        out_3, err_3 = p_3d.communicate(timeout=15)
        assert p_comp.returncode == 0, out_c + err_c
        assert p_3d.returncode == 0, out_3 + err_3
        print(f'[PASS] 3 simultaneous clients (Holder 96MiB + CUDA SGEMM + 3D Viewer + SMI) 0 collisions!')

        # 3. SIGKILL the holder -> daemon must auto-reap ALL 96 MiB VRAM + code with 0 leak!
        os.kill(holder.pid, signal.SIGKILL)
        holder.wait(timeout=3)
        time.sleep(0.15)
        s_after = _smi(SOCK)
        assert s_after['vram_used_bytes'] == 0, f'VRAM leak after SIGKILL: {s_after}'
        print(f'[PASS] SIGKILL crash auto-reap verified: 96 MiB -> 0 B leaked, daemon alive ({s_after["launches"]} launches)')

        # Print pretty human table from fermi-smi
        pretty = subprocess.run([str(DIST / 'fermi-smi'), '--sock', SOCK], capture_output=True, text=True, check=True)
        print(pretty.stdout.strip())
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)


def test_systemd_user_service() -> None:
    UNIT_DIR.mkdir(parents=True, exist_ok=True)
    svc_sock = '/tmp/fermi_drv.sock'
    unit_text = (
        '[Unit]\n'
        'Description=Fermi-Servigon Ring-3 NVIDIA GF108M GPU Daemon (0 sudo)\n'
        'After=default.target\n\n'
        '[Service]\n'
        'Type=simple\n'
        f'ExecStart={DIST / "fermi-daemon"} {BAR0} {BAR1} {svc_sock} --live\n'
        'Restart=on-failure\n'
        'RestartSec=1\n\n'
        '[Install]\n'
        'WantedBy=default.target\n'
    )
    UNIT_PATH.write_text(unit_text)
    subprocess.run(['systemctl', '--user', 'daemon-reload'], check=True)
    subprocess.run(['systemctl', '--user', 'start', 'fermi-daemon.service'], check=True)
    try:
        _wait_sock(Path(svc_sock), timeout=5.0)
        st = _smi(svc_sock)
        assert st['vram_total_bytes'] == 480 * 1024 * 1024 and st['mhz'] == 540
        print(f'[PASS] systemd --user fermi-daemon.service live verified ({st["mhz"]} MHz, {st["therm_c"]}C)')
    finally:
        subprocess.run(['systemctl', '--user', 'stop', 'fermi-daemon.service'], check=True)
        time.sleep(0.2)


def main() -> int:
    test_multiclient_and_sigkill_reap()
    test_systemd_user_service()
    print('[PASS] Gate M1 COMPLETE!')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

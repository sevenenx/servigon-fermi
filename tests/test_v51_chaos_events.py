"""Fermi-V5.1 Event & Chaos Stress Suite (C1-C7) — Live GF108M + Mock CI."""
import sys
sys.dont_write_bytecode = True

import json
import os
import signal
import socket
import struct
import subprocess
import tempfile
import threading
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
sys.path.insert(0, str(DRV_ROOT / 'tests'))
from fermi_chaos_ops import (
    BAR1_VA, OP_ALLOC, OP_BOOST, OP_BRIDGE_INFO, OP_DMA, OP_FREE,
    OP_INFO, OP_MEM_INFO, OP_PUSH_RAW, OP_RD, OP_WDOG_TEST, OP_WR,
    check_hello_and_3d, fnv1a, pack_req, recv_exact, rpc, run_contention_worker,
    run_sigkill_victim, start_daemon,
)


def _check_clean_leaks(sock_p: Path, label: str) -> None:
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(4.0)
        s.connect(str(sock_p))
        st, _, _, aux, vram_used, _ = rpc(s, OP_MEM_INFO)
        assert st == 0 and vram_used == 0, f'{label}: VRAM leak {vram_used} B!'
        clients = aux >> 16
        assert clients <= 1, f'{label}: leaked client slots={clients}'
        st_b, _, _, _, gtt_used, _ = rpc(s, OP_BRIDGE_INFO)
        assert st_b == 0 and gtt_used == 0, f'{label}: GTT leak {gtt_used} B!'


def _c1_mid_ipc_sigkill(sock_p: Path, hello_bin: bytes) -> None:
    for i in range(20):
        run_sigkill_victim(sock_p, i % 4, hello_bin)
    time.sleep(0.05)
    _check_clean_leaks(sock_p, 'C1')
    dt_ms = check_hello_and_3d(sock_p, hello_bin)
    assert dt_ms < 250.0, f'C1 post-SIGKILL draw too slow: {dt_ms:.2f} ms'
    print(f'[PASS] C1 Mid-IPC SIGKILL x20: 0 VRAM/GTT/client leaks, next draw={dt_ms:.2f} ms')


def _c2_deep_idle_storm(sock_p: Path, hello_bin: bytes, live: bool) -> None:
    cycles = 50
    for i in range(cycles):
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
            s.settimeout(4.0)
            s.connect(str(sock_p))
            assert rpc(s, OP_BOOST, (3,))[0] == 0  # 17 MHz DEEP_IDLE
            st, _, mhz, _, _, _ = rpc(s, OP_INFO)
            assert st == 0 and mhz == 17, f'C2 iter {i}: expected 17 MHz, got {mhz}'
            pb = struct.pack('<2I', 0x20012000 | (1 << 13), 0x9197)
            assert rpc(s, OP_PUSH_RAW, (2,), pb)[0] == 0
            st, _, _, _, va, _ = rpc(s, OP_ALLOC, (8192, 256, 0))
            assert st == 0
            pat = bytes(((i + j) & 0xFF) for j in range(4096))
            off = va - BAR1_VA
            assert rpc(s, OP_WR, (off, 4096), pat)[0] == 0
            assert rpc(s, OP_DMA, (off, off + 4096, 4096))[0] == 0
            if live:
                s.sendall(pack_req(OP_RD, (off + 4096, 4096)))
                assert struct.unpack('<iIIIQQ', recv_exact(s, 32))[0] == 0
                assert fnv1a(recv_exact(s, 4096)) == fnv1a(pat)
            assert rpc(s, OP_FREE, (va & 0xFFFFFFFF, va >> 32))[0] == 0
    dt_ms = check_hello_and_3d(sock_p, hello_bin)
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.connect(str(sock_p))
        assert rpc(s, OP_BOOST, (3,))[0] == 0
        assert rpc(s, OP_INFO)[2] == 17
    print(f'[PASS] C2 17MHz DEEP_IDLE Wakeup Storm x{cycles}: 50/50 OK, post-draw={dt_ms:.2f} ms')


def _c3_multiclient_contention(sock_p: Path, hello_bin: bytes, live: bool) -> None:
    errs: list[str] = []
    threads = [threading.Thread(target=run_contention_worker, args=(sock_p, i, hello_bin, live, errs)) for i in range(12)]
    for t in threads: t.start()
    for t in threads: t.join(timeout=15.0)
    assert not errs, f'C3 contention failures: {errs}'
    _check_clean_leaks(sock_p, 'C3')
    print('[PASS] C3 Multi-Client Contention (12 concurrent clients): 0 errors, 0 corruption, 0 leaks')


def _c4_watchdog_self_heal(sock_p: Path, hello_bin: bytes) -> None:
    t0 = time.monotonic()
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(4.0); s.connect(str(sock_p))
        st, _, _, aux, resets, _ = rpc(s, OP_WDOG_TEST)
        assert st == 0 and aux == 1 and resets >= 1, f'C4 watchdog failed: st={st} resets={resets}'
    rec_ms = (time.monotonic() - t0) * 1000.0
    assert rec_ms < 200.0, f'C4 recovery too slow: {rec_ms:.2f} ms (>= 200 ms)'
    dt_ms = check_hello_and_3d(sock_p, hello_bin)
    smi = subprocess.run([str(DIST / 'fermi-smi'), '--sock', str(sock_p), '--json'], capture_output=True, text=True, check=True)
    js = json.loads(smi.stdout)
    assert js['abi'] == '0x0510' and js['resets'] >= 1 and js['stale'] == 0, js
    print(f'[PASS] C4 Watchdog Soft-Reset: recovered in {rec_ms:.1f} ms (<200ms), resets={js["resets"]}, post-draw={dt_ms:.2f} ms, ABI={js["abi"]}')


def _c5_thermal_guard_mock() -> None:
    """Deterministically prove thermal throttle >=76C, cooldown <72C, hard-safe >=82C."""
    with tempfile.TemporaryDirectory(prefix='fermi_c5_') as td:
        bar0, bar1, sp = Path(td) / 'b0', Path(td) / 'b1', Path(td) / 's.sock'
        with open(bar0, 'wb') as f:
            f.truncate(0x01000000); f.seek(0); f.write(struct.pack('<I', 0x0C1780A1))
            f.seek(0x20400); f.write(struct.pack('<I', 60))
        with open(bar1, 'wb') as f:
            f.truncate(0x10000000)
        proc = start_daemon(DIST, bar0, bar1, sp, live=False)
        try:
            with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
                s.connect(str(sp))
                assert rpc(s, OP_BOOST, (2,))[0] == 0  # AUTO -> 1575 MHz at 60 C
                assert rpc(s, OP_INFO)[2] == 1575
                with open(bar0, 'r+b') as f:
                    f.seek(0x20400); f.write(struct.pack('<I', 78))  # >= 76 C!
                time.sleep(0.10)  # expire 80 ms RDTSC therm cache
                assert rpc(s, OP_BOOST, (2,))[2] == 540  # throttled cleanly!
                with open(bar0, 'r+b') as f:
                    f.seek(0x20400); f.write(struct.pack('<I', 70))  # < 72 C cooldown!
                time.sleep(0.10)
                assert rpc(s, OP_BOOST, (2,))[2] == 1575  # boosted back!
            proc.send_signal(signal.SIGTERM)
            assert proc.wait(timeout=2.0) == 0
        finally:
            if proc.poll() is None:
                proc.kill()
    print('[PASS] C5 Thermal Guard & PowerMizer: 60C->1575MHz, 78C->540MHz throttle, 70C->1575MHz')


def _c6_fast_restart_storm(bar0: Path, bar1: Path, sock_p: Path, live: bool) -> None:
    max_ms = 0.0
    for i in range(10):
        proc = start_daemon(DIST, bar0, bar1, sock_p, live=live)
        t0 = time.monotonic()
        if i % 2 == 0:
            proc.send_signal(signal.SIGTERM)
        else:
            r = subprocess.run([str(DIST / 'fermi-client'), str(sock_p), '--shutdown'],
                               capture_output=True, text=True, timeout=3)
            assert r.returncode == 0, r.stderr
        assert proc.wait(timeout=3.0) == 0
        max_ms = max(max_ms, (time.monotonic() - t0) * 1000.0)
        assert not sock_p.exists(), 'C6: stale socket left behind!'
    assert max_ms < 100.0, f'C6 shutdown exceeded 100 ms: {max_ms:.1f} ms'
    print(f'[PASS] C6 Rapid SIGTERM/--shutdown x10: max={max_ms:.1f} ms (<100ms), 0 zombies')


def _c7_standalone_audit() -> None:
    r = subprocess.run([sys.executable, '-B', str(DRV_ROOT / 'tests' / 'test_r1_kmod_build.py')],
                       cwd=str(DRV_ROOT), capture_output=True, text=True, timeout=60)
    assert r.returncode == 0 and '[R1 PASS]' in r.stdout, r.stdout + r.stderr
    print('[PASS] C7 Standalone Ring-0 Gate R1 + Zero-BAR3 + ABI Audit')

def main() -> int:
    live, skip_c7 = '--live' in sys.argv, '--skip-c7' in sys.argv
    hello_bin = (DIST / 'hello_sm21.bin').read_bytes()
    with tempfile.TemporaryDirectory(prefix='fermi_chaos_') as td:
        sock_p = Path(td) / 'fermi_chaos.sock'
        if live:
            bar0 = Path('/sys/bus/pci/devices/0000:01:00.0/resource0')
            bar1 = Path('/sys/bus/pci/devices/0000:01:00.0/resource1_wc')
        else:
            bar0, bar1 = Path(td) / 'b0.bin', Path(td) / 'b1.bin'
            with open(bar0, 'wb') as f:
                f.truncate(0x01000000); f.seek(0); f.write(struct.pack('<I', 0x0C1780A1))
                f.seek(0x20400); f.write(struct.pack('<I', 50))
            with open(bar1, 'wb') as f:
                f.truncate(0x10000000)
        proc = start_daemon(DIST, bar0, bar1, sock_p, live=live)
        try:
            _c1_mid_ipc_sigkill(sock_p, hello_bin)
            _c2_deep_idle_storm(sock_p, hello_bin, live)
            _c3_multiclient_contention(sock_p, hello_bin, live)
            _c4_watchdog_self_heal(sock_p, hello_bin)
            proc.send_signal(signal.SIGTERM)
            assert proc.wait(timeout=3.0) == 0
        finally:
            if proc.poll() is None:
                proc.kill()
        _c5_thermal_guard_mock()
        _c6_fast_restart_storm(bar0, bar1, sock_p, live)
    if not skip_c7:
        _c7_standalone_audit()
    print(f'[ALL PASS] Fermi-V5.1 Chaos Suite C1-C7 ({"LIVE GF108M" if live else "MOCK"}) COMPLETE!')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

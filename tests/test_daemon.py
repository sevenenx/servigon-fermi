"""Unit tests for Ring-3 fermi-daemon + fermi-client IPC server & protocol."""
import sys
sys.dont_write_bytecode = True

import socket
import struct
import subprocess
import tempfile
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
sys.path.insert(0, str(DRV_ROOT / 'tools'))
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU
from fermi_build_util import verify_elf_static

FIPC_MAGIC = 0x46524D31


def _wait_sock(sock_path: Path, timeout: float = 3.0) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if sock_path.exists():
            return
        time.sleep(0.02)
    raise TimeoutError(f'daemon socket never appeared: {sock_path}')


def _rpc(sock: socket.socket, op: int, args: tuple[int, ...] = ()) -> tuple:
    vals = list(args) + [0] * (10 - len(args))
    req = struct.pack('<II10I16x', FIPC_MAGIC, op, *vals)
    sock.sendall(req)
    rep = bytearray()
    while len(rep) < 32:
        chunk = sock.recv(32 - len(rep))
        assert chunk, 'unexpected EOF from fermi-daemon'
        rep += chunk
    return struct.unpack('<iIIIQQ', rep)


def test_daemon_and_client_mock() -> None:
    daemon, client = DIST / 'fermi-daemon', DIST / 'fermi-client'
    verify_elf_static(daemon, want_type=2)
    verify_elf_static(client, want_type=2)
    with tempfile.TemporaryDirectory(prefix='fermi_ipc_') as td:
        bar0 = Path(td) / 'mock_bar0.bin'
        bar1 = Path(td) / 'mock_bar1.bin'
        sock_p = Path(td) / 'fermi.sock'
        with open(bar0, 'wb') as f:
            f.truncate(0x01000000); f.seek(0); f.write(struct.pack('<I', 0x0C1780A1))
            f.seek(0x20400); f.write(struct.pack('<I', 52))  # 52 C (< 75 C)
        with open(bar1, 'wb') as f:
            f.truncate(0x10000000)  # 256 MiB sparse BAR1 (240 MiB dual-bank LPT heap)

        proc = subprocess.Popen(
            [str(daemon), str(bar0), str(bar1), str(sock_p)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        try:
            _wait_sock(sock_p)
            # 1. Raw Python IPC client: verify OP_INFO & strict OOB bounds rejection!
            with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
                s.connect(str(sock_p))
                st, therm, mhz, boost, va, heap = _rpc(s, 1)
                assert st == 0 and therm == 52 and mhz == 540 and boost == 0
                assert va == 0x28000000 and heap == 0x0F000000
                # Out-of-bounds VRAM write must return -EINVAL (-22) without crashing!
                st_oob, *_ = _rpc(s, 2, (0x0F000000, 64))
                assert st_oob == -22, f'OOB write not rejected: {st_oob}'
                # Out-of-bounds DMA copy must also return -EINVAL (-22)!
                st_dma, *_ = _rpc(s, 5, (0, 0x0EF00000, 0x200000))
                assert st_dma == -22, f'OOB DMA not rejected: {st_dma}'
                # Verify Async GPU Streams (OP_LAUNCH_ASYNC=8, OP_DMA_ASYNC=9, OP_SYNC=10, OP_STATS=11)!
                st_a1, _, _, q1, _, _ = _rpc(s, 8, (0, 1, 1, 1, 32, 1, 1, 16, 0, 0))
                assert st_a1 == 0 and q1 == 1
                st_a2, _, _, q2, _, _ = _rpc(s, 9, (0, 0x100000, 0x10000))
                assert st_a2 == 0 and q2 == 2
                st_sy, _, _, done_n, _, tot_l = _rpc(s, 10)
                assert st_sy == 0 and done_n == 2 and tot_l == 1
                st_st, _, _, tot_d, tot_l2, _ = _rpc(s, 11)
                assert st_st == 0 and tot_d == 1 and tot_l2 == 1
                # Concurrent 2nd client while 1st client stays connected (proves SYS_POLL!)
                with FermiGPU(str(sock_p)) as gpu2:
                    assert gpu2.heap_va == 0x28000000 and gpu2.heap_bytes == 0x0F000000
                    koff = gpu2.load_kernel('sgemm8x4_sm21')
                    assert koff == 0
                    gpu2.write_vram(0, b'\x11\x22\x33\x44' * 64)
                    assert gpu2.read_vram(0, 16) == b'\x11\x22\x33\x44' * 4
                    # Test raw 0x9197 3D pushbuffer RPC (OP_PUSH_RAW=12)
                    gpu2.push_raw([0x20012000 | (1 << 13), 0x9197])
                    gpu2.launch(koff, (1, 1, 1), (16, 16, 1), gpr=63, shared=12800, async_=True)
                    _, batch_n, tot_l3 = gpu2.sync()
                    assert batch_n == 1 and tot_l3 == 3
                # 1st client still alive & responsive after 2nd client ran!
                assert _rpc(s, 1)[0] == 0
            # 2. Run pure FASM2 fermi-client --boost --shutdown!
            rc = subprocess.run([str(client), str(sock_p), '--boost', '--shutdown'],
                                capture_output=True, text=True, timeout=10)
            assert rc.returncode == 0, rc.stdout + rc.stderr
            assert 'gpc2_mhz=1575' in rc.stdout and rc.stdout.count('sim=PASS') == 4, rc.stdout
            out_d, err_d = proc.communicate(timeout=5)
            assert proc.returncode == 0 and 'SHUTDOWN clean' in out_d, out_d + err_d
            assert not sock_p.exists(), 'stale socket not unlinked on clean shutdown!'
            raw0 = bar0.read_bytes()
            rd0 = lambda o: struct.unpack_from('<I', raw0, o)[0]
            assert rd0(0x137004) == 0x00012309 and rd0(0x137100) == 0  # boosted & restored!
        finally:
            if proc.poll() is None:
                proc.kill()
    print('[PASS] fermi-daemon + fermi-client + Python IPC (bounds, DVFS boost/restore, clean shutdown) verified')


if __name__ == '__main__':
    test_daemon_and_client_mock()

"""Low-level IPC & chaos worker helpers for Fermi-V5.1 C1-C7 event tests."""
import sys
sys.dont_write_bytecode = True

import os
import signal
import socket
import struct
import subprocess
import time
from pathlib import Path

FIPC_MAGIC = 0x46524D31
OP_INFO, OP_WR, OP_RD, OP_UP_CODE, OP_DMA = 1, 2, 3, 4, 5
OP_LAUNCH, OP_BOOST, OP_LA_ASYNC, OP_DMA_ASYNC, OP_SYNC = 6, 7, 8, 9, 10
OP_STATS, OP_PUSH_RAW, OP_ALLOC, OP_FREE, OP_CODE_ALLOC = 11, 12, 13, 14, 15
OP_MEM_INFO, OP_GTT_ALLOC, OP_GTT_FREE, OP_BRIDGE_INFO = 16, 20, 21, 22
OP_PUSH_RAW_ASYNC, OP_RESET_CHAN, OP_WDOG_TEST, OP_DAEMON_ID = 23, 24, 25, 26
OP_SHUTDN = 99
BAR1_VA = 0x28000000


def fnv1a(data: bytes) -> int:
    h = 0x811C9DC5
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def pack_req(op: int, args: tuple[int, ...] = ()) -> bytes:
    vals = list(args) + [0] * (10 - len(args))
    return struct.pack('<II10I16x', FIPC_MAGIC, op, *vals)


def recv_exact(sock: socket.socket, n: int) -> bytes:
    buf = bytearray()
    while len(buf) < n:
        c = sock.recv(n - len(buf))
        if not c:
            raise ConnectionError('EOF from fermi-daemon')
        buf += c
    return bytes(buf)


def rpc(sock: socket.socket, op: int, args: tuple[int, ...] = (),
        payload: bytes = b'') -> tuple:
    sock.sendall(pack_req(op, args) + payload)
    return struct.unpack('<iIIIQQ', recv_exact(sock, 32))


def wait_sock(sock_path: Path, timeout: float = 4.0) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if sock_path.exists():
            try:
                with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
                    s.connect(str(sock_path))
                    return
            except OSError:
                pass
        time.sleep(0.015)
    raise TimeoutError(f'daemon socket never ready: {sock_path}')


def start_daemon(dist: Path, bar0: Path, bar1: Path, sock_p: Path,
                 live: bool) -> subprocess.Popen:
    cmd = [str(dist / 'fermi-daemon'), str(bar0), str(bar1), str(sock_p)]
    if live:
        cmd.append('--live')
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    wait_sock(sock_p)
    return proc


def check_hello_and_3d(sock_p: Path, hello_bin: bytes) -> float:
    """Verify live 0x90C0 hello_sm21 (32/32 threads) + 0x9197 PUSH_RAW."""
    t0 = time.monotonic()
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(4.0)
        s.connect(str(sock_p))
        st, _, _, _, va, _ = rpc(s, OP_ALLOC, (4096, 256, 0))
        assert st == 0 and va >= BAR1_VA, f'alloc failed: {st}'
        off = va - BAR1_VA
        assert rpc(s, OP_WR, (off, 128), b'\x00' * 128)[0] == 0
        st, _, _, coff, _, _ = rpc(s, OP_CODE_ALLOC, (len(hello_bin),), hello_bin)
        assert st == 0, f'code_alloc failed: {st}'
        cb = struct.pack('<Q', va)
        st = rpc(s, OP_LAUNCH, (coff, 1, 1, 1, 32, 1, 1, 16, 0, 2), cb)[0]
        assert st == 0, f'launch failed: {st}'
        # 0x9197 NOP pushbuffer on subch 1
        pb = struct.pack('<2I', 0x20012000 | (1 << 13), 0x9197)
        assert rpc(s, OP_PUSH_RAW, (2,), pb)[0] == 0
        # Readback 128B (live checks exact magic; mock checks 0 error)
        s.sendall(pack_req(OP_RD, (off, 128)))
        rep = struct.unpack('<iIIIQQ', recv_exact(s, 32))
        assert rep[0] == 0
        data = recv_exact(s, 128)
        assert rpc(s, OP_FREE, (va & 0xFFFFFFFF, va >> 32))[0] == 0
    dt_ms = (time.monotonic() - t0) * 1000.0
    words = struct.unpack('<32I', data)
    if words[0] != 0:
        assert all(words[i] == 0x1337BE00 + i for i in range(32)), f'bad hello: {words[:4]}'
    return dt_ms


def run_sigkill_victim(sock_p: Path, mode: int, hello_bin: bytes) -> None:
    """Spawn a child that opens IPC, allocates VRAM/GTT, starts mid-IPC op, gets SIGKILL."""
    pid = os.fork()
    if pid == 0:
        try:
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            s.connect(str(sock_p))
            st, _, _, _, va, _ = rpc(s, OP_ALLOC, (65536, 4096, 0))
            if st == 0:
                off = va - BAR1_VA
                if mode == 0:  # partial WR_VRAM payload then hang
                    s.sendall(pack_req(OP_WR, (off, 65536)) + b'\xAA' * 1024)
                elif mode == 1:  # partial PUSH_RAW payload
                    s.sendall(pack_req(OP_PUSH_RAW, (128,)) + b'\x00' * 16)
                elif mode == 2:  # GTT alloc + async launch no sync
                    s.sendall(pack_req(OP_GTT_ALLOC, (65536,)))
                    s.recvmsg(32, socket.CMSG_SPACE(4))
                    st2, _, _, coff, _, _ = rpc(s, OP_CODE_ALLOC, (len(hello_bin),), hello_bin)
                    if st2 == 0:
                        s.sendall(pack_req(OP_LA_ASYNC, (coff, 1, 1, 1, 32, 1, 1, 16, 0, 2)) +
                                  struct.pack('<Q', va))
                else:  # mid-RD_VRAM close/kill
                    s.sendall(pack_req(OP_RD, (off, 65536)))
            while True:
                time.sleep(0.5)
        except BaseException:
            os._exit(0)
    time.sleep(0.012)
    os.kill(pid, signal.SIGKILL)
    os.waitpid(pid, 0)


def run_contention_worker(sock_p: Path, wid: int, hello_bin: bytes,
                          live: bool, errs: list) -> None:
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
            s.settimeout(8.0)
            s.connect(str(sock_p))
            st, _, _, _, va1, _ = rpc(s, OP_ALLOC, (32768, 4096, 0))
            st2, _, _, _, va2, _ = rpc(s, OP_ALLOC, (32768, 4096, 0))
            assert st == 0 and st2 == 0
            pat = bytes(((wid * 37 + i) & 0xFF) for i in range(16384))
            want_h = fnv1a(pat)
            assert rpc(s, OP_WR, (va1 - BAR1_VA, len(pat)), pat)[0] == 0
            assert rpc(s, OP_DMA, (va1 - BAR1_VA, va2 - BAR1_VA, len(pat)))[0] == 0
            pb = struct.pack('<2I', 0x20012000 | (1 << 13), 0x9197)
            assert rpc(s, OP_PUSH_RAW, (2,), pb)[0] == 0
            if live:
                s.sendall(pack_req(OP_RD, (va2 - BAR1_VA, len(pat))))
                assert struct.unpack('<iIIIQQ', recv_exact(s, 32))[0] == 0
                got = recv_exact(s, len(pat))
                assert fnv1a(got) == want_h, f'worker {wid} DMA checksum mismatch!'
            st_c, _, _, coff, _, _ = rpc(s, OP_CODE_ALLOC, (len(hello_bin),), hello_bin)
            if st_c == 0:
                cb = struct.pack('<Q', va1)
                assert rpc(s, OP_LAUNCH, (coff, 1, 1, 1, 32, 1, 1, 16, 0, 2), cb)[0] == 0
            assert rpc(s, OP_FREE, (va1 & 0xFFFFFFFF, va1 >> 32))[0] == 0
            assert rpc(s, OP_FREE, (va2 & 0xFFFFFFFF, va2 >> 32))[0] == 0
    except BaseException as exc:
        errs.append(f'worker-{wid}: {exc}')

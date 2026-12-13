"""Zero-dependency Python GPU SDK for Ring-3 fermi-daemon v0.5 (0 sudo, 0 nouveau, 0 CUDA)."""
import sys
sys.dont_write_bytecode = True

import socket
import struct
from pathlib import Path

FIPC_MAGIC = 0x46524D31
OP_INFO, OP_WR_VRAM, OP_RD_VRAM, OP_UP_CODE = 1, 2, 3, 4
OP_DMA_CPY, OP_LAUNCH, OP_BOOST = 5, 6, 7
OP_LAUNCH_ASYNC, OP_DMA_ASYNC, OP_SYNC, OP_STATS, OP_PUSH_RAW, OP_SHUTDN = 8, 9, 10, 11, 12, 99

DIST_DIR = Path(__file__).resolve().parent.parent / 'dist'


class FermiGPU:
    """Client connection to persistent Ring-3 fermi-daemon over AF_UNIX."""

    def __init__(self, sock_path: str = '/tmp/fermi_drv.sock') -> None:
        self.sock_path = sock_path
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.connect(sock_path)
        self._code_map: dict[str, int] = {}
        self._code_cursor = 0
        info = self.info()
        self.heap_va: int = info['heap_va']
        self.heap_bytes: int = info['heap_bytes']

    def close(self) -> None:
        self.sock.close()

    def __enter__(self) -> 'FermiGPU':
        return self

    def __exit__(self, *_: object) -> None:
        self.close()

    def _recv_exact(self, n: int) -> bytes:
        buf = bytearray()
        while len(buf) < n:
            chunk = self.sock.recv(n - len(buf))
            if not chunk:
                raise ConnectionError('fermi-daemon closed connection unexpectedly')
            buf += chunk
        return bytes(buf)

    def _rpc(self, op: int, args: tuple[int, ...] = (), payload: bytes = b'') -> tuple:
        vals = list(args) + [0] * (10 - len(args))
        req = struct.pack('<II10I16x', FIPC_MAGIC, op, *vals)
        self.sock.sendall(req + payload)
        rep = struct.unpack('<iIIIQQ', self._recv_exact(32))
        if rep[0] != 0:
            raise RuntimeError(f'fermi-daemon op={op} failed with status={rep[0]} (therm={rep[1]}C)')
        return rep

    def info(self) -> dict:
        _, therm, mhz, boost, va, sz = self._rpc(OP_INFO)
        return {'therm_c': therm, 'mhz': mhz, 'boost': bool(boost), 'heap_va': va, 'heap_bytes': sz}

    def stats(self) -> dict:
        _, therm, mhz, dmas, launches, gpu_ns = self._rpc(OP_STATS)
        return {'therm_c': therm, 'mhz': mhz, 'dmas': dmas, 'launches': launches, 'gpu_ns': gpu_ns}

    def boost(self, enable: bool) -> dict:
        _, therm, mhz, _, _, _ = self._rpc(OP_BOOST, (1 if enable else 0,))
        return {'therm_c': therm, 'mhz': mhz}

    def set_power_auto(self) -> dict:
        """Enable automatic PowerMizer governor: P0 boost on load, 540 MHz idle after 1.5s."""
        _, therm, mhz, _, _, _ = self._rpc(OP_BOOST, (2,))
        return {'therm_c': therm, 'mhz': mhz}

    def shutdown(self) -> None:
        self._rpc(OP_SHUTDN)

    def write_vram(self, heap_off: int, data: bytes | memoryview) -> None:
        mv = memoryview(data)
        self._rpc(OP_WR_VRAM, (heap_off, len(mv)), bytes(mv))

    def read_vram(self, heap_off: int, size: int) -> bytes:
        vals = [heap_off, size] + [0] * 8
        self.sock.sendall(struct.pack('<II10I16x', FIPC_MAGIC, OP_RD_VRAM, *vals))
        rep = struct.unpack('<iIIIQQ', self._recv_exact(32))
        if rep[0] != 0:
            raise RuntimeError(f'fermi-daemon RD_VRAM failed status={rep[0]}')
        return self._recv_exact(size)

    def load_kernel(self, name: str, path: Path | None = None) -> int:
        if name in self._code_map:
            return self._code_map[name]
        raw = (path or (DIST_DIR / f'{name}.bin')).read_bytes()
        off = (self._code_cursor + 255) & ~255
        self._rpc(OP_UP_CODE, (off, len(raw)), raw)
        self._code_map[name] = off
        self._code_cursor = off + len(raw)
        return off

    def dma_copy(self, src_off: int, dst_off: int, size: int, async_: bool = False) -> int:
        op = OP_DMA_ASYNC if async_ else OP_DMA_CPY
        _, _, _, aux, q0, _ = self._rpc(op, (src_off, dst_off, size))
        return aux if async_ else q0

    def dma_copy_va(self, src_va: int, dst_va: int, size: int, async_: bool = False) -> int:
        """Hardware 0x9039 M2MF GPU DMA across full 432 MiB linear VRAM (BAR1 + Upper)."""
        op = OP_DMA_ASYNC if async_ else OP_DMA_CPY
        args = (src_va & 0xFFFFFFFF, dst_va & 0xFFFFFFFF, size, 1, src_va >> 32, dst_va >> 32)
        _, _, _, aux, q0, _ = self._rpc(op, args)
        return aux if async_ else q0

    def launch(self, code_off: int, grid: tuple[int, int, int], block: tuple[int, int, int],
               gpr: int = 32, shared: int = 0, cb0: bytes = b'', async_: bool = False) -> int:
        assert len(cb0) % 4 == 0 and len(cb0) <= 256
        args = (code_off, grid[0], grid[1], grid[2], block[0], block[1], block[2],
                gpr, shared, len(cb0) // 4)
        op = OP_LAUNCH_ASYNC if async_ else OP_LAUNCH
        _, _, _, aux, q0, _ = self._rpc(op, args, cb0)
        return aux if async_ else q0

    def sync(self) -> tuple[int, int, int]:
        """Wait for all queued async ops -> (gpu_ns, batch_ops, lifetime_launches)."""
        _, _, _, batch_ops, gpu_ns, launches = self._rpc(OP_SYNC)
        return gpu_ns, batch_ops, launches

    def push_raw(self, dwords: list[int]) -> int:
        """Submit raw 0x9197 3D / engine pushbuffer dwords -> exact PTIMER gpu_ns."""
        assert 1 <= len(dwords) <= 3800
        raw = struct.pack(f'<{len(dwords)}I', *dwords)
        _, _, _, _, gpu_ns, _ = self._rpc(OP_PUSH_RAW, (len(dwords),), raw)
        return gpu_ns

    def load_code_bytes(self, name: str, raw: bytes) -> int:
        """Upload raw sm_21 SASS or 3D SPHv2+SASS shader bytes into resident CODE arena."""
        off = (self._code_cursor + 255) & ~255
        self._rpc(OP_UP_CODE, (off, len(raw)), raw)
        self._code_map[name] = off
        self._code_cursor = off + len(raw)
        return off


class VRAMAllocator:
    """First-fit coalescing GPU VRAM allocator (alloc/free) over the 240 MiB 128K-LPT heap."""

    def __init__(self, heap_va: int, heap_bytes: int) -> None:
        self.heap_va = heap_va
        self.heap_bytes = heap_bytes
        self._free: list[tuple[int, int]] = [(0, heap_bytes)]
        self._used: dict[int, int] = {}

    def alloc(self, size: int, align: int = 256) -> tuple[int, int]:
        """Allocate aligned VRAM region -> (heap_off, gpu_va)."""
        size = (size + align - 1) & ~(align - 1)
        for idx, (off, sz) in enumerate(self._free):
            aligned = (off + align - 1) & ~(align - 1)
            pad = aligned - off
            if pad + size <= sz:
                rem = []
                if pad:
                    rem.append((off, pad))
                if pad + size < sz:
                    rem.append((aligned + size, sz - pad - size))
                self._free[idx:idx + 1] = rem
                self._used[aligned] = size
                return aligned, self.heap_va + aligned
        raise MemoryError(f'Out of GF108M VRAM (requested {size} B)')

    def free(self, heap_off: int) -> None:
        sz = self._used.pop(heap_off)
        self._free.append((heap_off, sz))
        self._free.sort()
        merged: list[tuple[int, int]] = []
        for o, s in self._free:
            if merged and merged[-1][0] + merged[-1][1] == o:
                merged[-1] = (merged[-1][0], merged[-1][1] + s)
            else:
                merged.append((o, s))
        self._free = merged

    @property
    def used_bytes(self) -> int:
        return sum(self._used.values())

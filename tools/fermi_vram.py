"""Unified 480 MiB GF108M VRAM Manager: 240M BAR1-WC + 192M Upper Linear + 48M Tiled."""
import sys
sys.dont_write_bytecode = True

from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fermi_sdk import FermiGPU, VRAMAllocator

VA_BAR1_HEAP = 0x28000000
BAR1_BYTES = 0x0F000000                      # 240 MiB directly CPU-mapped WC
VA_UPPER_HEAP = 0x38000000
UPPER_BYTES = 0x0C000000                     # 192 MiB GPU-direct via 0x9039 DMA
VA_TILED_RT = 0x48000000
TILED_RT_BYTES = 0x02000000                  #  32 MiB kind=0xFE block-linear RT/tex
VA_TILED_Z = 0x50000000
TILED_Z_BYTES = 0x01000000                   #  16 MiB kind=0x7B Z32_FLOAT ZETA
TOTAL_VRAM_BYTES = BAR1_BYTES + UPPER_BYTES + TILED_RT_BYTES + TILED_Z_BYTES  # 480 MiB!
STAGING_SIZE = 16 * 1024 * 1024              # 16 MiB BAR1 staging window for Upper DMA


class UnifiedVRAMManager:
    """Manages 480 MiB (93.75% of 512 MiB DDR3) with transparent hardware GPU DMA staging."""

    def __init__(self, gpu: FermiGPU, reserve_staging: int = STAGING_SIZE) -> None:
        self.gpu = gpu
        self.bar1 = VRAMAllocator(VA_BAR1_HEAP, BAR1_BYTES)
        self.upper = VRAMAllocator(VA_UPPER_HEAP, UPPER_BYTES)
        self.tiled_rt = VRAMAllocator(VA_TILED_RT, TILED_RT_BYTES)
        self.tiled_z = VRAMAllocator(VA_TILED_Z, TILED_Z_BYTES)
        self.stage_off, self.stage_va = self.bar1.alloc(reserve_staging, align=65536)
        self.stage_bytes = reserve_staging

    def alloc_linear(self, size: int, prefer_upper: bool = False, align: int = 4096) -> tuple[str, int, int]:
        """Allocate linear GPU VRAM across BAR1 (240M) + Upper (192M) -> (pool, off, gpu_va)."""
        order = (('upper', self.upper), ('bar1', self.bar1)) if prefer_upper else (('bar1', self.bar1), ('upper', self.upper))
        for name, pool in order:
            try:
                off, va = pool.alloc(size, align=align)
                return name, off, va
            except MemoryError:
                continue
        raise MemoryError(f'Out of GF108M linear VRAM ({size} B requested)')

    def free_linear(self, pool: str, off: int) -> None:
        (self.bar1 if pool == 'bar1' else self.upper).free(off)

    def write_va(self, gpu_va: int, data: bytes | memoryview) -> int:
        """Write arbitrary data to ANY linear GPU VA (BAR1 direct or Upper via 0x9039 DMA)."""
        mv = memoryview(data)
        n = len(mv)
        if VA_BAR1_HEAP <= gpu_va and gpu_va + n <= VA_BAR1_HEAP + BAR1_BYTES:
            self.gpu.write_vram(gpu_va - VA_BAR1_HEAP, mv)
            return 0
        total_ns = 0
        pos = 0
        while pos < n:
            chunk = min(self.stage_bytes, n - pos)
            self.gpu.write_vram(self.stage_off, mv[pos:pos + chunk])
            total_ns += self.gpu.dma_copy_va(self.stage_va, gpu_va + pos, chunk)
            pos += chunk
        return total_ns

    def read_va(self, gpu_va: int, size: int) -> tuple[bytes, int]:
        """Read arbitrary bytes from ANY linear GPU VA -> (bytes, dma_gpu_ns)."""
        if VA_BAR1_HEAP <= gpu_va and gpu_va + size <= VA_BAR1_HEAP + BAR1_BYTES:
            return self.gpu.read_vram(gpu_va - VA_BAR1_HEAP, size), 0
        out = bytearray(size)
        total_ns = 0
        pos = 0
        while pos < size:
            chunk = min(self.stage_bytes, size - pos)
            total_ns += self.gpu.dma_copy_va(gpu_va + pos, self.stage_va, chunk)
            out[pos:pos + chunk] = self.gpu.read_vram(self.stage_off, chunk)
            pos += chunk
        return bytes(out), total_ns

    def gpu_memcpy(self, src_va: int, dst_va: int, size: int) -> int:
        """Pure GPU-internal 0x9039 M2MF VRAM->VRAM DMA copy (chunks <= 64 MiB)."""
        total_ns = 0
        pos = 0
        while pos < size:
            chunk = min(64 * 1024 * 1024, size - pos)
            total_ns += self.gpu.dma_copy_va(src_va + pos, dst_va + pos, chunk)
            pos += chunk
        return total_ns

    def gpu_memcpy_fast(self, src_va: int, dst_va: int, size: int) -> int:
        """Full-DDR3-bandwidth 128-bit SM VRAM->VRAM copy (~11.5 GB/s, 16B-aligned)."""
        import struct
        assert (src_va & 15) == 0 and (dst_va & 15) == 0 and (size & 15) == 0
        koff = self.gpu.load_kernel('memcpy128_sm21')
        n_vec4 = size // 16
        grid_x = (n_vec4 + 511) // 512
        cb0 = struct.pack('<QQII', src_va, dst_va, n_vec4, 0)
        return self.gpu.launch(koff, (grid_x, 1, 1), (256, 1, 1), gpr=20, shared=0, cb0=cb0)

    @property
    def total_mapped_mib(self) -> int:
        return TOTAL_VRAM_BYTES // (1024 * 1024)

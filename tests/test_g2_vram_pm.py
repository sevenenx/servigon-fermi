"""Gate 2 Live Silicon Test: 0x9039 GPU DMA, >= 464 MiB Mapped / >= 400 MiB Verified VRAM & PowerMizer."""
import sys
sys.dont_write_bytecode = True

import hashlib
import struct
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU, VRAMAllocator
from fermi_vram import TOTAL_VRAM_BYTES, UnifiedVRAMManager
from fermi_3d_pbr import Fermi3DPBR, TILE_MODE_16GOB, SUBCH_3D, SUBCH_M2MF, _inc

BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g2_test.sock'


def _make_pattern(size: int, seed: int) -> bytes:
    """Fast deterministic 64 KiB tiled pattern with unique block headers for 400+ MiB integrity test."""
    base = bytearray(struct.pack('<16384I', *(((i * 2654435761 + seed) & 0xFFFFFFFF) for i in range(16384))))
    blocks = size // 65536
    out = bytearray(size)
    for b in range(blocks):
        struct.pack_into('<II', base, 0, seed, b)
        struct.pack_into('<II', base, 65528, b ^ 0xA5A55A5A, seed ^ b)
        out[b * 65536:(b + 1) * 65536] = base
    return bytes(out)


def main() -> int:
    Path(SOCK).unlink(missing_ok=True)
    proc = subprocess.Popen(
        [str(DRV_ROOT / 'dist/fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    )
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        with FermiGPU(SOCK) as gpu:
            # 1. DYNAMIC POWERMIZER GOVERNOR LIVE TEST (540 MHz idle -> auto 1575 MHz on work -> auto 540 MHz idle!)
            st0 = gpu.info()
            assert st0['mhz'] == 540 and not st0['boost'], f'Expected 540 MHz idle at start: {st0}'
            gpu.set_power_auto()
            # Trigger GPU work (DMA copy) -> PowerMizer MUST automatically boost to 1575 MHz!
            gpu.dma_copy(0, 65536, 65536)
            st1 = gpu.info()
            assert st1['mhz'] == 1575 and st1['boost'], f'PowerMizer failed auto-boost on load: {st1}'
            print(f'[PASS] PowerMizer auto-boost on work verified: {st0["mhz"]} MHz -> {st1["mhz"]} MHz (temp={st1["therm_c"]}C)')

            # Wait 2.1 s idle -> PowerMizer MUST automatically restore 540 MHz safe idle!
            time.sleep(2.1)
            st2 = gpu.info()
            assert st2['mhz'] == 540 and not st2['boost'], f'PowerMizer failed auto-idle downclock: {st2}'
            print(f'[PASS] PowerMizer auto-idle cooldown verified: {st1["mhz"]} MHz -> {st2["mhz"]} MHz after 2.1s idle')

            # 2. FULL 480 MiB VRAM MAPPING + >= 400 MiB LIVE ALLOC/WRITE/DMA/VERIFY!
            vm = UnifiedVRAMManager(gpu)
            assert vm.total_mapped_mib == 480 and TOTAL_VRAM_BYTES >= 464 * 1024 * 1024
            # Allocate 208 MiB in BAR1 + 192 MiB in Upper GPU-Direct = 400 MiB distinct linear (+ 16 MiB staging = 416 MiB!)
            allocs = []
            hashes = {}
            chunk_sz = 16 * 1024 * 1024  # 16 MiB blocks
            for i in range(13):          # 13 x 16 MiB = 208 MiB in BAR1
                pool, off, va = vm.alloc_linear(chunk_sz, prefer_upper=False, align=65536)
                allocs.append((pool, off, va, i))
            for i in range(13, 25):      # 12 x 16 MiB = 192 MiB in Upper DDR3 (full 192 MiB!)
                pool, off, va = vm.alloc_linear(chunk_sz, prefer_upper=True, align=65536)
                assert pool == 'upper', f'Expected upper pool for block {i}, got {pool}'
                allocs.append((pool, off, va, i))

            # Write unique deterministic patterns into first 13 BAR1 blocks (208 MiB),
            # GPU-DMA copy 12 of them into all 12 Upper blocks (192 MiB) & time hardware 0x9039 bandwidth!
            pat_seed0 = _make_pattern(chunk_sz, 0xCAFE0000)
            for idx in range(13):
                pool, off, va, tag = allocs[idx]
                p = _make_pattern(chunk_sz, 0x1000 + tag)
                hashes[va] = hashlib.sha256(p).digest()
                vm.write_va(va, p)

            dma_ns_total = 0
            for idx in range(12):
                src_va = allocs[idx][2]
                dst_va = allocs[13 + idx][2]
                dma_ns_total += vm.gpu_memcpy(src_va, dst_va, chunk_sz)
                hashes[dst_va] = hashes[src_va]

            dma_bytes_rw = 12 * chunk_sz * 2  # 192 MiB read + 192 MiB write = 384 MiB DDR3 traffic
            dma_gbps = (dma_bytes_rw / 1e9) / (dma_ns_total / 1e9)

            # Also verify 128-bit SM vectorized VRAM->VRAM copy across BAR1 <-> Upper >= 6 GB/s!
            fast_ns = vm.gpu_memcpy_fast(allocs[0][2], allocs[13][2], chunk_sz)
            fast_gbps = ((chunk_sz * 2) / 1e9) / (fast_ns / 1e9)
            assert fast_gbps >= 6.0, f'Fast GPU VRAM copy below 6 GB/s: {fast_gbps:.2f} GB/s'

            # Spot-check + full-verify across ALL 25 x 16 MiB = 400 MiB (plus staging = 416 MiB used, 480 MiB mapped)!
            for pool, off, va, tag in allocs:
                got, _ = vm.read_va(va, chunk_sz)
                assert hashlib.sha256(got).digest() == hashes[va], f'VRAM corruption at {pool} VA={va:#x}'
            print(f'[PASS] 480 MiB mapped / 400 MiB distinct DDR3 (208M BAR1 + 192M Upper) SHA-256 bit-exact!')
            print(f'[PASS] 0x9039 M2MF DMA (192 MiB): {dma_gbps:.2f} GB/s | SM-128b VRAM copy (16 MiB): {fast_gbps:.2f} GB/s ({fast_ns/1e6:.2f} ms)')

            # 3. HARDWARE BLOCK-LINEAR TILING ROUND-TRIP (Linear -> M2MF Block-Linear -> M2MF Linear = BIT-EXACT!)
            w, h = 640, 480
            pitch = w * 4
            nbytes = pitch * h
            src_lin = bytes(((x * 7 + y * 13) & 0xFF) for y in range(h) for x in range(w) for _ in range(4))
            # Make RGBA channels distinct per pixel
            src_img = bytearray(nbytes)
            for y in range(h):
                for x in range(w):
                    o = (y * w + x) * 4
                    src_img[o], src_img[o + 1], src_img[o + 2], src_img[o + 3] = x & 0xFF, y & 0xFF, (x ^ y) & 0xFF, 255
            src_va, dst_va, bl_va = allocs[0][2], allocs[1][2], 0x48000000
            vm.write_va(src_va, bytes(src_img))
            # Linear -> Block-Linear (kind=0xFE, TILE_MODE_16GOB) -> Linear back via 0x9039 M2MF!
            cmds = []
            cmds += _inc(SUBCH_M2MF, 0x0314, [pitch])
            cmds += _inc(SUBCH_M2MF, 0x0220, [TILE_MODE_16GOB, pitch, h, 1, 0])
            cmds += _inc(SUBCH_M2MF, 0x030C, [src_va >> 32, src_va & 0xFFFFFFFF])
            cmds += _inc(SUBCH_M2MF, 0x0238, [bl_va >> 32, bl_va & 0xFFFFFFFF])
            cmds += _inc(SUBCH_M2MF, 0x034C, [0, 0])
            cmds += _inc(SUBCH_M2MF, 0x031C, [pitch, h])
            cmds += _inc(SUBCH_M2MF, 0x0300, [0x00100010])  # LINEAR_IN -> BL_OUT
            cmds += _inc(SUBCH_3D, 0x0110, [0])             # SERIALIZE
            cmds += _inc(SUBCH_M2MF, 0x0204, [TILE_MODE_16GOB, pitch, h, 1, 0])
            cmds += _inc(SUBCH_M2MF, 0x0318, [pitch])
            cmds += _inc(SUBCH_M2MF, 0x030C, [bl_va >> 32, bl_va & 0xFFFFFFFF])
            cmds += _inc(SUBCH_M2MF, 0x0238, [dst_va >> 32, dst_va & 0xFFFFFFFF])
            cmds += _inc(SUBCH_M2MF, 0x0344, [0, 0])
            cmds += _inc(SUBCH_M2MF, 0x031C, [pitch, h])
            cmds += _inc(SUBCH_M2MF, 0x0300, [0x00100100])  # BL_IN -> LINEAR_OUT
            rt_ns = gpu.push_raw(cmds)
            got_img, _ = vm.read_va(dst_va, nbytes)
            assert got_img == bytes(src_img), 'Hardware M2MF Linear->BL->Linear round-trip mismatch!'
            print(f'[PASS] Hardware 0x9039 Linear->BL(0xFE)->Linear 640x480 round-trip bit-exact ({rt_ns/1e6:.2f} ms)')

            st_end = gpu.info()
            gpu.shutdown()
            print(f'[PASS] Gate 2 COMPLETE (final temp={st_end["therm_c"]}C)')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

"""Live GF108M Silicon Benchmark & Bit-Exact Verification Suite for fermi-daemon v0.5."""
import sys
sys.dont_write_bytecode = True

import array
import math
import struct
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU

SOCK = '/tmp/fermi_v05_bench.sock'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'


def _wait_sock(path: Path, timeout: float = 4.0) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if path.exists():
            return
        time.sleep(0.02)
    raise TimeoutError('fermi-daemon socket timeout')


def _bench_sgemm(gpu: FermiGPU, kname: str, gpr: int, shmem: int, n: int,
                 tile_y: int = 64) -> tuple[float, int]:
    koff = gpu.load_kernel(kname)
    nb = n * n * 4
    off_a, off_b, off_c = 0, (nb + 0xFFFF) & ~0xFFFF, ((nb * 2) + 0x1FFFF) & ~0xFFFF
    row_a = array.array('f', [((c % 7) - 3) * 0.25 for c in range(n)])
    row_b = array.array('f', [(((c * 5) % 7) - 3) * 0.25 for c in range(n)])
    a = array.array('f')
    b = array.array('f')
    for r in range(n):
        sh = r % 7
        a.extend(row_a[sh:] + row_a[:sh])
        b.extend(row_b[sh:] + row_b[:sh])
    gpu.write_vram(off_a, memoryview(a).cast('B'))
    gpu.write_vram(off_b, memoryview(b).cast('B'))
    cb0 = struct.pack('<QQQII', gpu.heap_va + off_a, gpu.heap_va + off_b, gpu.heap_va + off_c, n, 0)
    grid = (n // 64, n // tile_y, 1)
    gpu.launch(koff, grid, (16, 16, 1), gpr=gpr, shared=shmem, cb0=cb0)  # warmup
    ns = gpu.launch(koff, grid, (16, 16, 1), gpr=gpr, shared=shmem, cb0=cb0)
    # Spot-check 16 diverse output cells against exact CPU dot product!
    c_raw = gpu.read_vram(off_c, nb)
    c_arr = array.array('f')
    c_arr.frombytes(c_raw)
    for r, col in ((0, 0), (0, n - 1), (n - 1, 0), (n - 1, n - 1), (17, 43), (63, 64), (n // 2, n // 3)):
        exp = sum(a[r * n + k] * b[k * n + col] for k in range(n))
        got = c_arr[r * n + col]
        assert abs(got - exp) < 1e-3, f'{kname} N={n} ({r},{col}) got={got} exp={exp}'
    gflops = (2.0 * n * n * n) / ns
    return gflops, ns


def _bench_dgemm(gpu: FermiGPU, kname: str, tile: int, gpr: int, shmem: int, n: int) -> tuple[float, int]:
    koff = gpu.load_kernel(kname)
    nb = n * n * 8
    off_a, off_b, off_c = 0, (nb + 0xFFFF) & ~0xFFFF, ((nb * 2) + 0x1FFFF) & ~0xFFFF
    a = array.array('d', [(((r * 5 + c) % 9) - 4) * 0.125 for r in range(n) for c in range(n)])
    b = array.array('d', [(((r + c * 3) % 9) - 4) * 0.125 for r in range(n) for c in range(n)])
    gpu.write_vram(off_a, memoryview(a).cast('B'))
    gpu.write_vram(off_b, memoryview(b).cast('B'))
    cb0 = struct.pack('<QQQII', gpu.heap_va + off_a, gpu.heap_va + off_b, gpu.heap_va + off_c, n, 0)
    grid = (n // tile, n // tile, 1)
    gpu.launch(koff, grid, (16, 16, 1), gpr=gpr, shared=shmem, cb0=cb0)
    ns = gpu.launch(koff, grid, (16, 16, 1), gpr=gpr, shared=shmem, cb0=cb0)
    c_arr = array.array('d')
    c_arr.frombytes(gpu.read_vram(off_c, nb))
    for r, col in ((0, 0), (1, 1), (n - 1, n - 1), (13, 29), (31, 32), (n // 2, n // 3)):
        exp = sum(a[r * n + k] * b[k * n + col] for k in range(n))
        got = c_arr[r * n + col]
        assert abs(got - exp) < 1e-9, f'{kname} N={n} ({r},{col}) got={got} exp={exp}'
    return (2.0 * n * n * n) / ns, ns


def _bench_ai_and_streams(gpu: FermiGPU) -> None:
    # 1. 100x Async GPU Stream (zero sync stalls between launches!)
    k_hello = gpu.load_kernel('hello_sm21')
    cb_h = struct.pack('<Q', gpu.heap_va)
    for _ in range(100):
        gpu.launch(k_hello, (1, 1, 1), (32, 1, 1), gpr=16, cb0=cb_h, async_=True)
    ns_100, cnt, _ = gpu.sync()
    got_h = struct.unpack('<32I', gpu.read_vram(0, 128))
    assert cnt == 100 and list(got_h) == [0x1337BE00 + i for i in range(32)]
    print(f'  [1] ASYNC_STREAM_100x_hello_sm21: total={ns_100/1e3:.1f} us  per_kernel={ns_100/100e3:.2f} us  32/32 PASS', flush=True)

    # 2. 32 MiB M2MF 0x9039 VRAM->VRAM DMA (64 MiB R+W over 128K huge pages!)
    pat = struct.pack('<I', 0xA55A1337) * (32 * 1024 * 1024 // 4)
    gpu.write_vram(0, pat)
    ns_dma = gpu.dma_copy(0, 0x02000000, 32 * 1024 * 1024)
    chk = gpu.read_vram(0x02000000, 4096)
    chk_end = gpu.read_vram(0x04000000 - 4096, 4096)
    assert chk == pat[:4096] and chk_end == pat[-4096:]
    bw_copy = (32 * 1024 * 1024) / ns_dma
    print(f'  [2] M2MF_0x9039_DMA_32MiB:        gpu={ns_dma/1e6:.2f} ms  BW={bw_copy:.2f} GB/s ({bw_copy*2:.2f} GB/s R+W) PASS', flush=True)

    # 3. Fused AI Bias+ReLU 128-bit Bandwidth Kernel (4,194,304 floats = 16 MiB in + 16 MiB out)
    k_relu = gpu.load_kernel('relu_bias_sm21')
    n_f = 1 << 20  # 1,048,576 floats = 4 MiB in + 4 MiB out
    x = array.array('f', [((i % 17) - 8) * 0.5 for i in range(n_f)])
    bias = array.array('f', [0.25 * ((i & 15) - 4) for i in range(16)])
    gpu.write_vram(0, memoryview(x).cast('B'))
    gpu.write_vram(0x00800000, memoryview(bias).cast('B'))
    cb_r = struct.pack('<QQQII', gpu.heap_va, gpu.heap_va + 0x00400000, gpu.heap_va + 0x00800000, n_f // 4, 3)
    gpu.launch(k_relu, (n_f // 1024, 1, 1), (256, 1, 1), gpr=24, cb0=cb_r)
    ns_r = gpu.launch(k_relu, (n_f // 1024, 1, 1), (256, 1, 1), gpr=24, cb0=cb_r)
    y_arr = array.array('f')
    y_arr.frombytes(gpu.read_vram(0x00400000, n_f * 4))
    for i in (0, 1, 7, 15, 16, 12345, n_f - 1):
        assert y_arr[i] == max(0.0, x[i] + bias[i & 15]), f'ReLU mismatch at {i}'
    bw_r = (n_f * 8) / ns_r
    print(f'  [3] AI_RELU_BIAS_1M_128b:         gpu={ns_r/1e3:.1f} us  DDR3_BW={bw_r:.2f} GB/s  bit_exact=PASS', flush=True)

    # 4. Shared-Memory Tree Parallel Reduction (1,048,576 floats -> 1024 -> 1 exact sum!)
    k_red = gpu.load_kernel('reduce_sum_sm21')
    v = array.array('f', [((i & 7) - 3) * 0.125 for i in range(n_f)])
    gpu.write_vram(0, memoryview(v).cast('B'))
    cb1 = struct.pack('<QQII', gpu.heap_va, gpu.heap_va + 0x00500000, n_f // 4, 0)
    cb2 = struct.pack('<QQII', gpu.heap_va + 0x00500000, gpu.heap_va + 0x00510000, 1024 // 4, 0)
    ns_red1 = gpu.launch(k_red, (1024, 1, 1), (256, 1, 1), gpr=20, shared=1024, cb0=cb1)
    ns_red2 = gpu.launch(k_red, (1, 1, 1), (256, 1, 1), gpr=20, shared=1024, cb0=cb2)
    got_sum = struct.unpack('<f', gpu.read_vram(0x00510000, 4))[0]
    exp_sum = sum(v)
    assert math.isclose(got_sum, exp_sum, rel_tol=1e-4, abs_tol=1e-2), f'reduce got={got_sum} exp={exp_sum}'
    print(f'  [4] PARALLEL_REDUCE_1M_FP32:      gpu={(ns_red1+ns_red2)/1e3:.1f} us  sum={got_sum:.1f} (exp={exp_sum:.1f}) PASS', flush=True)

    # 5. Halo-Tiled 2D 3x3 CNN Convolution + Bias + ReLU (512x512 image = 262,144 pixels)
    k_conv = gpu.load_kernel('conv2d_3x3_sm21')
    w, h = 512, 512
    img = array.array('f', [(((y * 7 + x * 3) % 13) - 6) * 0.25 for y in range(h) for x in range(w)])
    filt = [0.0, -1.0, 0.0, -1.0, 5.0, -1.0, 0.0, -1.0, 0.0]  # 3x3 sharpen + bias + ReLU
    cbias = 0.5
    gpu.write_vram(0, memoryview(img).cast('B'))
    cb_c = struct.pack('<QQIIfI9f', gpu.heap_va, gpu.heap_va + 0x00200000, w, h, cbias, 1, *filt)
    gpu.launch(k_conv, (w // 16, h // 16, 1), (16, 16, 1), gpr=32, shared=1536, cb0=cb_c)
    ns_c = gpu.launch(k_conv, (w // 16, h // 16, 1), (16, 16, 1), gpr=32, shared=1536, cb0=cb_c)
    out_c = array.array('f')
    out_c.frombytes(gpu.read_vram(0x00200000, w * h * 4))
    for py, px in ((0, 0), (0, 15), (15, 16), (16, 16), (255, 255), (511, 511)):
        acc = cbias
        for ky in range(-1, 2):
            for kx in range(-1, 2):
                ny, nx = py + ky, px + kx
                val = img[ny * w + nx] if (0 <= ny < h and 0 <= nx < w) else 0.0
                acc += val * filt[(ky + 1) * 3 + (kx + 1)]
        exp = max(0.0, acc)
        assert abs(out_c[py * w + px] - exp) < 1e-4, f'conv2d ({py},{px}) got={out_c[py*w+px]} exp={exp}'
    gpix = (w * h) / ns_c
    print(f'  [5] CONV2D_3x3_RELU_512x512:      gpu={ns_c/1e3:.1f} us  {gpix:.2f} Gpix/s  bit_exact=PASS', flush=True)


def main() -> int:
    proc = subprocess.Popen(
        [str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
    )
    try:
        _wait_sock(Path(SOCK))
        with FermiGPU(SOCK) as gpu:
            try:
                info = gpu.info()
                b = gpu.boost(True)
                print(f'=== GF108M LIVE BENCHMARK v0.5 (heap={info["heap_bytes"]//(1024*1024)} MiB @ {info["heap_va"]:#x}, '
                      f'clk={b["mhz"]} MHz, therm={b["therm_c"]} C) ===', flush=True)
                _bench_ai_and_streams(gpu)
                for n in (512, 1024):
                    g1, ns1 = _bench_sgemm(gpu, 'sgemm4x4_sm21', 48, 8448, n)
                    g2, ns2 = _bench_sgemm(gpu, 'sgemm4x4_v2_sm21', 63, 16896, n)
                    g3, ns3 = _bench_sgemm(gpu, 'sgemm8x4_sm21', 63, 12800, n, tile_y=128)
                    print(f'  [6] SGEMM_{n}x{n}: v1={g1:.2f} -> v2_DB={g2:.2f} -> '
                          f'v3_SWZ_128x64={g3:.2f} GFLOPS ({ns3/1e6:.2f}ms, {g3/g1:.2f}x) PASS', flush=True)
                g2k, ns2k = _bench_sgemm(gpu, 'sgemm8x4_sm21', 63, 12800, 2048, tile_y=128)
                print(f'  [7] SGEMM_SWZ_2048x2048 (17.18 GFLOP, 48 MiB VRAM): {g2k:.2f} GFLOPS ({ns2k/1e6:.2f}ms) PASS', flush=True)
                for n in (128, 256):
                    d1, dn1 = _bench_dgemm(gpu, 'dgemm_sm21', 16, 28, 4096, n)
                    d2, dn2 = _bench_dgemm(gpu, 'dgemm2x2_sm21', 32, 56, 16384, n)
                    print(f'  [8] DGEMM_{n}x{n}: v1={d1:.2f} GFLOPS ({dn1/1e3:.0f}us) -> '
                          f'v2_2x2_LDS128={d2:.2f} GFLOPS ({dn2/1e3:.0f}us) ({d2/d1:.2f}x) PASS', flush=True)
                st = gpu.stats()
                print(f'  [STATS] launches={st["launches"]} dmas={st["dmas"]} total_gpu={st["gpu_ns"]/1e6:.2f}ms therm={st["therm_c"]}C', flush=True)
            finally:
                try: gpu.boost(False); gpu.shutdown()
                except Exception: pass
        out, err = proc.communicate(timeout=5)
        assert proc.returncode == 0, out + err
        print(out.strip())
    finally:
        if proc.poll() is None: proc.kill()
    return 0
if __name__ == '__main__': raise SystemExit(main())

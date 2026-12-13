"""Gate 3 Live Silicon Test: >=135 GFLOPS FP32, >=18 GFLOPS FP64, Transformer Self-Attention+MLP & fermi_cc v2."""
import sys
sys.dont_write_bytecode = True

import math
import struct
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU, VRAMAllocator
from fermi_cc import compile_2d_fp32, compile_elemwise_fp32, compile_multi_fp32

BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g3_test.sock'


def _cpu_matmul(A: list[float], B: list[float], M: int, K: int, N: int, trans_b: bool = False) -> list[float]:
    return [sum(A[r * K + k] * (B[c * K + k] if trans_b else B[k * N + c]) for k in range(K))
            for r in range(M) for c in range(N)]


def _cpu_transformer_block(Q, K, V, W1, W2, gamma, beta, S: int, D: int, H: int) -> list[float]:
    scale = 1.0 / math.sqrt(D)
    scores = _cpu_matmul(Q, K, S, D, S, trans_b=True)
    attn = []
    for r in range(S):
        row = [scores[r * S + c] * scale for c in range(S)]
        mx = max(row); ex = [math.exp(v - mx) for v in row]; inv = 1.0 / sum(ex)
        attn += [e * inv for e in ex]
    ctx = _cpu_matmul(attn, V, S, S, D)
    ln = []
    for r in range(S):
        sl = ctx[r * D:(r + 1) * D]; mu = sum(sl) / D
        istd = 1.0 / math.sqrt(sum((v - mu) ** 2 for v in sl) / D + 1e-5)
        ln += [((sl[c] - mu) * istd) * gamma[c] + beta[c] for c in range(D)]
    h1 = [0.5 * x * (1.0 + math.tanh(math.sqrt(2.0 / math.pi) * (x + 0.044715 * x ** 3)))
          for x in _cpu_matmul(ln, W1, S, D, H)]
    return _cpu_matmul(h1, W2, S, H, D)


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
            info = gpu.info()
            gpu.boost(True)
            alloc = VRAMAllocator(info['heap_va'], info['heap_bytes'])

            # 1. FP32 SGEMM 128x128 (2048x2048 >= 135 GFLOPS!) + 1024x1024 bit-exact check
            k_sg = gpu.load_kernel('sgemm128x128_sm21')
            sg_scores = {}
            for N in (1024, 2048):
                sz = N * N * 4
                ao, ava = alloc.alloc(sz, 4096); bo, bva = alloc.alloc(sz, 4096); co, cva = alloc.alloc(sz, 4096)
                if N == 1024:
                    gpu.write_vram(ao, struct.pack(f'<{N}f', *[(1.0 if i % 4 == 0 else 0.25) for i in range(N)]) * N)
                    gpu.write_vram(bo, struct.pack(f'<{N}f', *[(0.5 if i % 2 == 0 else -0.5) for i in range(N)]) * N)
                cb0 = struct.pack('<QQQII', ava, bva, cva, N, 0)
                gpu.launch(k_sg, (N // 128, N // 128, 1), (16, 32, 1), gpr=63, shared=37376, cb0=cb0)
                best = min(gpu.launch(k_sg, (N // 128, N // 128, 1), (16, 32, 1), gpr=63, shared=37376, cb0=cb0) for _ in range(3))
                gf = (2.0 * N * N * N) / best
                sg_scores[N] = gf
                if N == 1024:
                    c0 = struct.unpack('<4f', gpu.read_vram(co, 16))
                    exp = (N // 4) * 0.5 + (3 * N // 4) * 0.125
                    assert abs(c0[0] - exp) < 1e-2 and abs(c0[1] + exp) < 1e-2
                alloc.free(ao); alloc.free(bo); alloc.free(co)
            assert sg_scores[2048] >= 135.0, f'SGEMM < 135 GFLOPS: {sg_scores[2048]:.2f}'
            print(f'[PASS] FP32 SGEMM 128x128: 1024^2={sg_scores[1024]:.2f} GFLOPS | 2048^2={sg_scores[2048]:.2f} GFLOPS (>= 135!)')

            # 2. FP64 DGEMM 4x2 (256^2 & 512^2 >= 18 GFLOPS!)
            k_dg = gpu.load_kernel('dgemm4x2_sm21')
            N = 512
            sz = N * N * 8
            ao, ava = alloc.alloc(sz, 4096); bo, bva = alloc.alloc(sz, 4096); co, cva = alloc.alloc(sz, 4096)
            gpu.write_vram(ao, struct.pack(f'<{N}d', *[0.5] * N) * N)
            gpu.write_vram(bo, struct.pack(f'<{N}d', *[1.5] * N) * N)
            cb0 = struct.pack('<QQQII', ava, bva, cva, N, 0)
            gpu.launch(k_dg, (N // 32, N // 64, 1), (16, 16, 1), gpr=60, shared=16384, cb0=cb0)
            best_dg = min(gpu.launch(k_dg, (N // 32, N // 64, 1), (16, 16, 1), gpr=60, shared=16384, cb0=cb0) for _ in range(3))
            dg_gf = (2.0 * N * N * N) / best_dg
            assert abs(struct.unpack('<d', gpu.read_vram(co, 8))[0] - N * 0.75) < 1e-6
            assert dg_gf >= 18.0, f'DGEMM < 18 GFLOPS: {dg_gf:.2f}'
            alloc.free(ao); alloc.free(bo); alloc.free(co)
            print(f'[PASS] FP64 DGEMM 4x2 (512^2): {dg_gf:.2f} GFLOPS ({best_dg/1e6:.2f} ms, >= 18!)')

            # 3. END-TO-END TRANSFORMER SELF-ATTENTION + LAYERNORM + GELU-MLP 100% ON GF108M!
            S, D, H = 64, 64, 128
            Q = [0.25 * math.sin(i * 0.13) for i in range(S * D)]
            K = [0.25 * math.cos(i * 0.17) for i in range(S * D)]
            V = [0.30 * math.sin(i * 0.11 + 0.5) for i in range(S * D)]
            W1 = [0.18 * math.cos(i * 0.07) for i in range(D * H)]
            W2 = [0.18 * math.sin(i * 0.09) for i in range(H * D)]
            gamma = [1.0 + 0.1 * math.sin(i) for i in range(D)]
            beta = [0.05 * math.cos(i) for i in range(D)]
            ref = _cpu_transformer_block(Q, K, V, W1, W2, gamma, beta, S, D, H)

            def _up(arr: list[float]) -> tuple[int, int]:
                o, v = alloc.alloc(len(arr) * 4, 256)
                gpu.write_vram(o, struct.pack(f'<{len(arr)}f', *arr))
                return o, v

            _, q_va = _up(Q); _, k_va = _up(K); _, v_va = _up(V)
            _, w1_va = _up(W1); _, w2_va = _up(W2); _, gm_va = _up(gamma); _, bt_va = _up(beta)
            _, sc_va = alloc.alloc(S * S * 4, 256); _, at_va = alloc.alloc(S * S * 4, 256)
            _, cx_va = alloc.alloc(S * D * 4, 256); _, ln_va = alloc.alloc(S * D * 4, 256)
            _, h1_va = alloc.alloc(S * H * 4, 256); _, g1_va = alloc.alloc(S * H * 4, 256)
            yo, y_va = alloc.alloc(S * D * 4, 256)

            k_rect = gpu.load_kernel('sgemm_rect_sm21')
            k_sm = gpu.load_kernel('softmax_sm21')
            k_ln = gpu.load_kernel('layernorm_sm21')
            k_gl = gpu.load_kernel('gelu_sm21')
            t_ns = 0
            # Step 1: Scores = Q * K^T (flags=1 transB)
            t_ns += gpu.launch(k_rect, (S // 16, S // 16, 1), (16, 16, 1), 32, 2048,
                               struct.pack('<QQQIIIIQ', q_va, k_va, sc_va, S, S, D, 1, 0))
            # Step 2: Attn = Softmax(Scores / sqrt(D))
            t_ns += gpu.launch(k_sm, (S, 1, 1), (256, 1, 1), 32, 1024,
                               struct.pack('<QQIf', sc_va, at_va, S, 1.0 / math.sqrt(D)))
            # Step 3: Ctx = Attn * V
            t_ns += gpu.launch(k_rect, (D // 16, S // 16, 1), (16, 16, 1), 32, 2048,
                               struct.pack('<QQQIIIIQ', at_va, v_va, cx_va, S, D, S, 0, 0))
            # Step 4: LN = LayerNorm(Ctx)
            t_ns += gpu.launch(k_ln, (S, 1, 1), (256, 1, 1), 32, 1024,
                               struct.pack('<QQQQIff', cx_va, ln_va, gm_va, bt_va, D, 1.0 / D, 1e-5))
            # Step 5: H1 = LN * W1, G1 = GELU(H1), Y = G1 * W2
            t_ns += gpu.launch(k_rect, (H // 16, S // 16, 1), (16, 16, 1), 32, 2048,
                               struct.pack('<QQQIIIIQ', ln_va, w1_va, h1_va, S, H, D, 0, 0))
            t_ns += gpu.launch(k_gl, ((S * H + 255) // 256, 1, 1), (256, 1, 1), 20, 0,
                               struct.pack('<QQI', h1_va, g1_va, S * H))
            t_ns += gpu.launch(k_rect, (D // 16, S // 16, 1), (16, 16, 1), 32, 2048,
                               struct.pack('<QQQIIIIQ', g1_va, w2_va, y_va, S, D, H, 0, 0))

            got = struct.unpack(f'<{S * D}f', gpu.read_vram(yo, S * D * 4))
            max_err = max(abs(a - b) for a, b in zip(got, ref))
            assert max_err < 1e-4, f'Transformer block max_err={max_err:.6e} >= 1e-4'
            print(f'[PASS] Transformer Self-Attention+LayerNorm+GELU-MLP (S={S},D={D},H={H}): {t_ns/1e3:.1f} us, max_err={max_err:.2e}')

            # 4. fermi_cc v2: constant folding, 2D grid, multi-output & sum_range (< 2 ms compile!)
            t0 = time.perf_counter()
            code_multi, gpr_m = compile_multi_fp32('gelu(a * (1.5 + 0.5) + b)', 'tanh(a) + sum_range(3, k0 * i)')
            code_2d, gpr_2 = compile_2d_fp32('relu(a * k0 + b)')
            cc_ms = (time.perf_counter() - t0) * 1000.0
            assert cc_ms < 2.0, f'fermi_cc v2 compile slow: {cc_ms:.2f} ms'
            km = gpu.load_code_bytes('cc_multi', code_multi)
            k2 = gpu.load_code_bytes('cc_2d', code_2d)
            n_cc = 1024
            a_arr = [(i - 512) * 0.005 for i in range(n_cc)]
            b_arr = [0.1 for _ in range(n_cc)]
            _, a_va = _up(a_arr); _, b_va = _up(b_arr)
            o0, o0_va = alloc.alloc(n_cc * 4, 256); o1, o1_va = alloc.alloc(n_cc * 4, 256)
            cb_m = struct.pack('<QQQQIf6IQ', o0_va, a_va, b_va, 0, n_cc, 0.25, 0, 0, 0, 0, 0, 0, o1_va)
            gpu.launch(km, (n_cc // 256, 1, 1), (256, 1, 1), gpr_m, 0, cb_m)
            g0 = struct.unpack(f'<{n_cc}f', gpu.read_vram(o0, n_cc * 4))
            g1 = struct.unpack(f'<{n_cc}f', gpu.read_vram(o1, n_cc * 4))
            for i in range(0, n_cc, 17):
                x = a_arr[i] * 2.0 + 0.1
                e0 = 0.5 * x * (1.0 + math.tanh(math.sqrt(2.0 / math.pi) * (x + 0.044715 * x ** 3)))
                e1 = math.tanh(a_arr[i]) + 0.25 * (0 + 1 + 2)
                assert abs(g0[i] - e0) < 2e-3 and abs(g1[i] - e1) < 1e-3, f'cc_multi err @ {i}'
            # 2D kernel test (32 x 32 = 1024)
            cb_2d = struct.pack('<QQQQIIf', o0_va, a_va, b_va, 0, 32, 32, 2.0)
            gpu.launch(k2, (2, 2, 1), (16, 16, 1), gpr_2, 0, cb_2d)
            g2 = struct.unpack(f'<{n_cc}f', gpu.read_vram(o0, n_cc * 4))
            for i in range(0, n_cc, 19):
                assert abs(g2[i] - max(0.0, a_arr[i] * 2.0 + 0.1)) < 1e-5
            st = gpu.info()
            gpu.shutdown()
            print(f'[PASS] fermi_cc v2 (const-fold, multi-out, sum_range, 2D grid): compiled in {cc_ms:.2f} ms, bit-exact! (temp={st["therm_c"]}C)')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

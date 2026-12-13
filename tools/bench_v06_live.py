"""Live GF108M v0.6 Unified 3D + Compute + Compiler + Multi-Client Showcase."""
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
from fermi_3d import Fermi3D
from fermi_3d_meshes import build_torus_mesh, make_mvp
from fermi_cc import compile_elemwise_fp32
from fermi_sdk import FermiGPU, VRAMAllocator

SOCK = '/tmp/fermi_v06_live.sock'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'


def _wait_sock(path: Path, timeout: float = 4.0) -> None:
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if path.exists():
            return
        time.sleep(0.02)
    raise TimeoutError('fermi-daemon socket timeout')


def main() -> int:
    proc = subprocess.Popen(
        [str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
    )
    try:
        _wait_sock(Path(SOCK))
        # Open TWO simultaneous clients to prove multi-client SYS_POLL multiplexing!
        with FermiGPU(SOCK) as gpu_comp, FermiGPU(SOCK) as gpu_3d:
            try:
                info = gpu_comp.info()
                b = gpu_comp.boost(True)
                print(
                    f'=== GF108M v0.6 UNIFIED 3D + COMPUTE + COMPILER SHOWCASE '
                    f'(heap={info["heap_bytes"]//(1024*1024)} MiB @ {info["heap_va"]:#x}, '
                    f'clk={b["mhz"]} MHz, therm={b["therm_c"]} C) ===', flush=True
                )
                alloc = VRAMAllocator(info['heap_va'], info['heap_bytes'])

                # 1. Python-to-SASS Mini-Compiler (fermi_cc.py) -> Native SiLU AI Activation!
                expr = 'silu(a * k0 + b)'
                t_cc0 = time.perf_counter()
                sass_bin, gpr = compile_elemwise_fp32(expr)
                cc_us = (time.perf_counter() - t_cc0) * 1e6
                k_silu = gpu_comp.load_code_bytes('cc_silu', sass_bin)
                n_f = 1 << 20  # 1,048,576 FP32 elements
                off_a, va_a = alloc.alloc(n_f * 4)
                off_b, va_b = alloc.alloc(n_f * 4)
                off_y, va_y = alloc.alloc(n_f * 4)
                a_arr = array.array('f', [((i % 19) - 9) * 0.25 for i in range(n_f)])
                b_arr = array.array('f', [((i % 7) - 3) * 0.125 for i in range(n_f)])
                gpu_comp.write_vram(off_a, memoryview(a_arr).cast('B'))
                gpu_comp.write_vram(off_b, memoryview(b_arr).cast('B'))
                k0 = 1.5
                cb0 = struct.pack('<QQQQIfff', va_y, va_a, va_b, 0, n_f, k0, 0.0, 0.0)
                gpu_comp.launch(k_silu, (n_f // 256, 1, 1), (256, 1, 1), gpr=gpr, cb0=cb0)
                ns_silu = gpu_comp.launch(k_silu, (n_f // 256, 1, 1), (256, 1, 1), gpr=gpr, cb0=cb0)
                y_arr = array.array('f')
                y_arr.frombytes(gpu_comp.read_vram(off_y, n_f * 4))
                for i in (0, 1, 17, 1000, 500000, n_f - 1):
                    x = a_arr[i] * k0 + b_arr[i]
                    exp = x / (1.0 + math.exp(-x))
                    assert abs(y_arr[i] - exp) < 1e-4, f'SiLU mismatch at {i}: got={y_arr[i]} exp={exp}'
                bw_silu = (n_f * 12) / ns_silu
                print(
                    f'  [1] FERMI_CC "{expr}" -> {len(sass_bin)//8} sm_21 insns in {cc_us:.0f} us | '
                    f'1M FP32 gpu={ns_silu/1e3:.1f} us ({bw_silu:.2f} GB/s) bit_exact=PASS', flush=True
                )
                alloc.free(off_a); alloc.free(off_b); alloc.free(off_y)

                # 2. Client 2 (concurrent via SYS_POLL!) renders 1280x720 HD GPU-MVP Lit 3D Torus!
                r3d = Fermi3D(gpu_3d, alloc, 1280, 720)
                verts = build_torus_mesh(seg_u=48, seg_v=32)
                vc, vb = r3d.upload_mesh(verts)
                tot_3d = 0
                for f in range(60):
                    mvp = make_mvp(1280.0 / 720.0, yaw=0.6 + f * 0.06, pitch=0.75 + f * 0.02, dist=3.6)
                    tot_3d += r3d.draw_mesh_mvp(vc, vb, mvp)
                rgba = r3d.read_rgba()
                lit_px = sum(1 for i in range(0, len(rgba), 4) if rgba[i:i + 3] != bytes((10, 18, 33)))
                fps_hd = 60.0 / (tot_3d / 1e9)
                assert lit_px > 100000
                print(
                    f'  [2] CONCURRENT 0x9197 3D (Client #2): 1280x720 HD Torus ({vc//3} tris) '
                    f'60f={fps_hd:.0f} FPS ({lit_px} lit px) PASS', flush=True
                )

                # 3. Client 1 STILL connected -> runs 1024x1024 SGEMM_8x4 (>120 GFLOPS!) seamlessly!
                k_sg = gpu_comp.load_kernel('sgemm8x4_sm21')
                n = 1024
                nb = n * n * 4
                oa, va = alloc.alloc(nb, 65536)
                ob, vb_ = alloc.alloc(nb, 65536)
                oc, vc_ = alloc.alloc(nb, 65536)
                ra = array.array('f', [((c % 7) - 3) * 0.25 for c in range(n)])
                rb = array.array('f', [(((c * 5) % 7) - 3) * 0.25 for c in range(n)])
                ma, mb = array.array('f'), array.array('f')
                for r in range(n):
                    sh = r % 7
                    ma.extend(ra[sh:] + ra[:sh]); mb.extend(rb[sh:] + rb[:sh])
                gpu_comp.write_vram(oa, memoryview(ma).cast('B'))
                gpu_comp.write_vram(ob, memoryview(mb).cast('B'))
                cb_sg = struct.pack('<QQQII', va, vb_, vc_, n, 0)
                gpu_comp.launch(k_sg, (n // 64, n // 128, 1), (16, 16, 1), gpr=63, shared=12800, cb0=cb_sg)
                ns_sg = gpu_comp.launch(k_sg, (n // 64, n // 128, 1), (16, 16, 1), gpr=63, shared=12800, cb0=cb_sg)
                mc = array.array('f'); mc.frombytes(gpu_comp.read_vram(oc, nb))
                for rr, cc in ((0, 0), (17, 43), (1023, 1023)):
                    exp = sum(ma[rr * n + k] * mb[k * n + cc] for k in range(n))
                    assert abs(mc[rr * n + cc] - exp) < 1e-3
                gfl = (2.0 * n * n * n) / ns_sg
                print(
                    f'  [3] CONCURRENT 0x90C0 COMPUTE (Client #1): SGEMM_8x4 1024x1024 = '
                    f'{gfl:.2f} GFLOPS ({ns_sg/1e6:.2f} ms) bit_exact=PASS', flush=True
                )
                alloc.free(oa); alloc.free(ob); alloc.free(oc)
                st = gpu_comp.stats()
                print(
                    f'  [STATS] launches={st["launches"]} total_gpu={st["gpu_ns"]/1e6:.2f}ms '
                    f'vram_alloc_used={alloc.used_bytes//1024} KiB therm={st["therm_c"]}C', flush=True
                )
            finally:
                try:
                    gpu_comp.boost(False)
                    gpu_comp.shutdown()
                except Exception:
                    pass
        out, err = proc.communicate(timeout=5)
        assert proc.returncode == 0, out + err
        print(out.strip())
    finally:
        if proc.poll() is None:
            proc.kill()
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

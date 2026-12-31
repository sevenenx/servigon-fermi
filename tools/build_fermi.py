"""Deterministic 2x FASM2 builder for Fermi-Compute v0.1 (0 libc, 0 RWX)."""
import sys
sys.dont_write_bytecode = True

import hashlib
import json
import os
import shutil
import subprocess
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_build_util import FASM2, run_loc4, verify_elf_static

SRC_DIR = DRV_ROOT / 'src'
ELFS = [
    ('fermi-probe', 'fermi_probe.asm'),
    ('fermi-selftest', 'fermi_selftest.asm'),
    ('fermi-run-sm21', 'fermi_run_sm21.asm'),
    ('fermi-gemm', 'fermi_gemm.asm'),
    ('fermi-devinit', 'fermi_devinit.asm'),
    ('fermi-bare-fence', 'fermi_bare_fence.asm'),
    ('fermi-bare-compute', 'fermi_bare_compute.asm'),
    ('fermi-bare-gemm', 'fermi_bare_gemm.asm'),
    ('fermi-daemon', 'fermi_daemon.asm'),
    ('fermi-client', 'fermi_client.asm'),
]
SASS_BINS = [
    ('hello_sm21.bin', 'hello_sm21.asm'),
    ('daxpy_sm21.bin', 'daxpy_sm21.asm'),
    ('sgemm_sm21.bin', 'sgemm_sm21.asm'),
    ('sgemm4x4_sm21.bin', 'sgemm4x4_sm21.asm'),
    ('sgemm4x4_v2_sm21.bin', 'sgemm4x4_v2_sm21.asm'),
    ('sgemm8x4_sm21.bin', 'sgemm8x4_sm21.asm'),
    ('sgemm8x4_v3_sm21.bin', 'sgemm8x4_v3_sm21.asm'),
    ('sgemm128x128_sm21.bin', 'sgemm128x128_sm21.asm'),
    ('dgemm_sm21.bin', 'dgemm_sm21.asm'),
    ('dgemm2x2_sm21.bin', 'dgemm2x2_sm21.asm'),
    ('dgemm4x2_sm21.bin', 'dgemm4x2_sm21.asm'),
    ('relu_bias_sm21.bin', 'relu_bias_sm21.asm'),
    ('reduce_sum_sm21.bin', 'reduce_sum_sm21.asm'),
    ('conv2d_3x3_sm21.bin', 'conv2d_3x3_sm21.asm'),
    ('memcpy128_sm21.bin', 'memcpy128_sm21.asm'),
    ('pack_rgb565_1x1_sm21.bin', 'pack_rgb565_1x1_sm21.asm'),
    ('pack_rgb565_2x2_sm21.bin', 'pack_rgb565_2x2_sm21.asm'),
    ('swizzle_xrgb8888_sm21.bin', 'swizzle_xrgb8888_sm21.asm'),
    ('softmax_sm21.bin', 'softmax_sm21.asm'),
    ('layernorm_sm21.bin', 'layernorm_sm21.asm'),
    ('gelu_sm21.bin', 'gelu_sm21.asm'),
    ('sgemm_rect_sm21.bin', 'sgemm_rect_sm21.asm'),
    ('sgemm_rect4x4_sm21.bin', 'sgemm_rect4x4_sm21.asm'),
    ('vp_color3d_sm21.bin', 'vp_color3d_sm21.asm'),
    ('vp_mvp3d_sm21.bin', 'vp_mvp3d_sm21.asm'),
    ('vp_pbr3d_sm21.bin', 'vp_pbr3d_sm21.asm'),
    ('fp_color3d_sm21.bin', 'fp_color3d_sm21.asm'),
    ('fp_phong_tex_sm21.bin', 'fp_phong_tex_sm21.asm'),
    ('nv12_to_xrgb8888_sm21.bin', 'nv12_to_xrgb8888_sm21.asm'),
    ('xrgb_to_nv12_sm21.bin', 'xrgb_to_nv12_sm21.asm'),
    ('idct8x8_sm21.bin', 'idct8x8_sm21.asm'),
    ('deinterlace_sm21.bin', 'deinterlace_sm21.asm'),
    ('sass_vectors.bin', 'sass_vectors.asm'),
]


def _asm(src: Path, dst: Path) -> None:
    r = subprocess.run([str(FASM2), str(src), str(dst)], cwd=SRC_DIR, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'FASM2 failed on {src.name}:\n{r.stdout}\n{r.stderr}')


def _build_pass(out_dir: Path) -> dict[str, bytes]:
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True)
    arts: dict[str, bytes] = {}
    for out_name, src_name in ELFS + SASS_BINS:
        dst = out_dir / out_name
        _asm(SRC_DIR / src_name, dst)
        if any(out_name == e[0] for e in ELFS):
            os.chmod(dst, 0o755)
        arts[out_name] = dst.read_bytes()
    return arts


def main() -> int:
    loc4_out = run_loc4(DRV_ROOT)
    print(f'[fermi_drv] {loc4_out}')

    b1 = _build_pass(DRV_ROOT / 'build/pass1')
    b2 = _build_pass(DRV_ROOT / 'build/pass2')
    for name in b1:
        if b1[name] != b2[name]:
            raise RuntimeError(f'Non-deterministic build artifact: {name}')

    dist = DRV_ROOT / 'dist'
    if dist.exists():
        shutil.rmtree(dist)
    dist.mkdir(parents=True)
    ko_src = DRV_ROOT / 'kmod' / 'fermi_bridge.ko'
    if ko_src.exists():
        shutil.copy2(ko_src, dist / 'fermi_bridge.ko')

    records = []
    for out_name, _ in ELFS:
        p = dist / out_name
        p.write_bytes(b1[out_name])
        os.chmod(p, 0o755)
        rec = verify_elf_static(p, want_type=2)
        records.append(rec)
    for out_name, _ in SASS_BINS:
        p = dist / out_name
        p.write_bytes(b1[out_name])
        raw = b1[out_name]
        if len(raw) == 0 or (len(raw) % 8) != 0:
            raise RuntimeError(f'{out_name}: invalid 64-bit SASS length {len(raw)}')
        records.append({
            'name': out_name,
            'bytes': len(raw),
            'insns': len(raw) // 8,
            'sha256': hashlib.sha256(raw).hexdigest(),
        })

    manifest = {
        'component': 'fermi-compute-v0.1',
        'target_gpu': 'NVIDIA GF108M (NVS 5400M, sm_21)',
        'zero_libc': True,
        'zero_rwx': True,
        'deterministic_2x': True,
        'loc4': loc4_out,
        'artifacts': records,
    }
    (dist / 'MANIFEST.json').write_text(json.dumps(manifest, indent=2) + '\n')
    (dist / 'SHA256SUMS').write_text(''.join(f"{r['sha256']}  {r['name']}\n" for r in records))
    shutil.rmtree(DRV_ROOT / 'build', ignore_errors=True)
    for r in records:
        extra = f" ({r['insns']} sm_21 insns)" if 'insns' in r else ' (ELF64 0-libc 0-RWX)'
        print(f"[fermi_drv] {r['name']:18s} {r['bytes']:6d} B  {r['sha256'][:16]}...{extra}")
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

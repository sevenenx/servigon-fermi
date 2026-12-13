"""Unit tests for v0.6 components: fermi_cc.py compiler, VRAMAllocator, and Fermi3D."""
import sys
sys.dont_write_bytecode = True

import struct
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_3d_meshes import build_torus_mesh, make_mvp
from fermi_cc import compile_elemwise_fp32
from fermi_sdk import VRAMAllocator


def test_vram_allocator() -> None:
    al = VRAMAllocator(0x28000000, 0x0F000000)
    o1, v1 = al.alloc(1024, align=4096)
    o2, v2 = al.alloc(8192, align=4096)
    o3, v3 = al.alloc(4096, align=4096)
    assert (o1, v1) == (0, 0x28000000) and (o2, v2) == (4096, 0x28001000) and o3 == 12288
    al.free(o2)
    al.free(o1)
    al.free(o3)
    assert al.used_bytes == 0 and al._free == [(0, 0x0F000000)]
    o4, _ = al.alloc(0x0E000000, align=65536)  # 224 MiB single block!
    assert o4 == 0
    al.free(o4)
    print('[PASS] VRAMAllocator (240 MiB coalescing free-list) verified')


def test_fermi_cc_compiler() -> None:
    # Verify automatic FFMA fusion (a * k0 + b emits FFMA 0x30..., NOT separate FMUL+FADD!)
    code_fma, gpr_fma = compile_elemwise_fp32('relu(a * k0 + b)')
    words_fma = struct.unpack(f'<{len(code_fma)//8}Q', code_fma)
    assert any((w >> 59) == 0x06 and (w & 7) == 0 for w in words_fma), 'Expected FFMA fusion!'
    assert any((w >> 59) == 0x01 and (w & 7) == 0 for w in words_fma), 'Expected FMNMX ReLU!'
    assert gpr_fma <= 32
    # Verify SiLU emits MUFU.EX2 + MUFU.RCP + FMUL
    code_silu, gpr_silu = compile_elemwise_fp32('silu(a * k0 + b)')
    words_silu = struct.unpack(f'<{len(code_silu)//8}Q', code_silu)
    assert any((w >> 56) == 0xC8 and ((w >> 26) & 7) == 2 for w in words_silu), 'Expected MUFU.EX2!'
    assert any((w >> 56) == 0xC8 and ((w >> 26) & 7) == 4 for w in words_silu), 'Expected MUFU.RCP!'
    assert gpr_silu <= 40
    # Verify 3D SPHv2 shader binaries built cleanly
    vp_col = (DIST / 'vp_color3d_sm21.bin').read_bytes()
    vp_mvp = (DIST / 'vp_mvp3d_sm21.bin').read_bytes()
    fp_col = (DIST / 'fp_color3d_sm21.bin').read_bytes()
    assert struct.unpack_from('<I', vp_col, 0)[0] == 0x00020461
    assert struct.unpack_from('<I', vp_mvp, 0)[0] == 0x00020461
    assert struct.unpack_from('<I', fp_col, 0)[0] == 0x00021462
    assert len(build_torus_mesh(16, 8)) == 16 * 8 * 6 and len(make_mvp(1.5, 0.5, 0.3)) == 16
    print(f'[PASS] fermi_cc.py (FFMA fusion, ReLU, SiLU) + 0x9197 SPHv2 3D shaders verified')


if __name__ == '__main__':
    test_vram_allocator()
    test_fermi_cc_compiler()

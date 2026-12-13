"""Full Hardware 0x9197 (FERMI_B) 3D Engine: Block-Linear RT + Z32 ZETA + TEX + Blend + Indexed."""
import sys
sys.dont_write_bytecode = True

import struct
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fermi_sdk import FermiGPU, VRAMAllocator

SUBCH_3D, SUBCH_M2MF = 1, 2
RT_RGBA8, ZETA_Z32F = 0xD5, 0x0A
TILE_MODE_16GOB = 0x40                       # 64B x 128 rows (16 GOBs, optimal 720p)
PRIM_TRIANGLES = 4
FD_VA_CB0_VP = 0x20140200
FD_VA_CB0_FP = 0x20140300
FD_VA_TIC = 0x20180000
FD_VA_TSC = 0x20190000
FD_VA_TILED_RT = 0x48000000                  # 32 MiB kind=0xFE block-linear pool
FD_VA_TILED_Z = 0x50000000                   # 16 MiB kind=0x7B Z32_FLOAT pool


def _f32(v: float) -> int:
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _inc(subch: int, method: int, vals: list[int]) -> list[int]:
    return [(1 << 29) | ((len(vals) & 0x1FFF) << 16) | ((subch & 7) << 13) | ((method >> 2) & 0xFFF)] + vals


def _noninc(subch: int, method: int, vals: list[int]) -> list[int]:
    return [(3 << 29) | ((len(vals) & 0x1FFF) << 16) | ((subch & 7) << 13) | ((method >> 2) & 0xFFF)] + vals


def _m2mf_inline(dst_va: int, words: list[int]) -> list[int]:
    cmds = _inc(SUBCH_M2MF, 0x0238, [dst_va >> 32, dst_va & 0xFFFFFFFF])
    cmds += _inc(SUBCH_M2MF, 0x031C, [len(words) * 4, 1])
    cmds += _inc(SUBCH_M2MF, 0x0300, [0x00100111])  # PUSH | LINEAR_IN | LINEAR_OUT | QUERY_SHORT
    cmds += _noninc(SUBCH_M2MF, 0x0304, words)
    return cmds


class Fermi3DPBR:
    """Hardware Block-Linear Z-buffered, Textured, Blinn-Phong 0x9197 3D Engine."""

    def __init__(self, gpu: FermiGPU, alloc: VRAMAllocator, width: int = 1280, height: int = 720) -> None:
        self.gpu, self.alloc, self.w, self.h = gpu, alloc, width, height
        self.pitch = width * 4
        self.fb_off, self.fb_va = alloc.alloc(self.pitch * height, align=4096)
        self.rt_bl_va = FD_VA_TILED_RT
        self.zeta_va = FD_VA_TILED_Z
        self.vp_off = gpu.load_kernel('vp_pbr3d_sm21')
        self.fp_off = gpu.load_kernel('fp_phong_tex_sm21')
        self.next_tic = 0

    def upload_indexed_mesh(self, verts16f: list[tuple], indices: list[int]) -> dict:
        raw_v = b''.join(struct.pack('<16f', *v) for v in verts16f)
        raw_i = struct.pack(f'<{len(indices)}I', *indices)
        v_off, v_va = self.alloc.alloc(len(raw_v), align=256)
        i_off, i_va = self.alloc.alloc(len(raw_i), align=256)
        self.gpu.write_vram(v_off, raw_v)
        self.gpu.write_vram(i_off, raw_i)
        return {'v_va': v_va, 'v_bytes': len(raw_v), 'i_va': i_va, 'i_bytes': len(raw_i), 'i_count': len(indices)}

    def upload_texture_rgba8(self, width: int, height: int, rgba: bytes, linear_filter: bool = True) -> int:
        pitch = width * 4
        assert len(rgba) == pitch * height and (pitch % 32) == 0
        t_off, t_va = self.alloc.alloc(len(rgba), align=256)
        self.gpu.write_vram(t_off, rgba)
        slot = self.next_tic
        self.next_tic += 1
        # TIC word0: A8B8G8R8 (8), UNORM(2) x4, swizzle X=R(2),Y=G(3),Z=B(4),W=A(5)
        tic = [
            0x2C692488,
            t_va & 0xFFFFFFFF,
            0xD005D000 | ((t_va >> 32) & 0xFF),      # NORMALIZED|BORDER_COL|PITCH|2D_NO_MIP
            pitch, width, (1 << 16) | height, 0, 0,
        ]
        filt = 0x62 if linear_filter else 0x51       # LINEAR+MIP_NONE vs NEAREST+MIP_NONE
        tsc = [0x00000000, filt, 0, 0, 0, 0, 0, 0]   # WRAP U/V/P
        cmds = _m2mf_inline(FD_VA_TIC + slot * 32, tic)
        cmds += _m2mf_inline(FD_VA_TSC + slot * 32, tsc)
        cmds += _inc(SUBCH_3D, 0x1334, [0])          # TIC_FLUSH
        cmds += _inc(SUBCH_3D, 0x1330, [0])          # TSC_FLUSH
        cmds += _inc(SUBCH_3D, 0x1338, [0])          # TEX_CACHE_CTL
        self.gpu.push_raw(cmds)
        return slot

    def _begin_frame_cmds(self, clear_rgba: tuple[float, float, float, float]) -> list[int]:
        cmds: list[int] = []
        cmds += _inc(SUBCH_3D, 0x0FF4, [self.w << 16, self.h << 16])
        # Block-Linear RT0 @ VA 0x48000000 (kind=0xFE, width in pixels!)
        cmds += _inc(SUBCH_3D, 0x0800, [
            self.rt_bl_va >> 32, self.rt_bl_va & 0xFFFFFFFF,
            self.w, self.h, RT_RGBA8, TILE_MODE_16GOB, 1, 0, 0,
        ])
        # Hardware Z32_FLOAT ZETA @ VA 0x50000000 (kind=0x7B)
        cmds += _inc(SUBCH_3D, 0x0FE0, [
            self.zeta_va >> 32, self.zeta_va & 0xFFFFFFFF, ZETA_Z32F, TILE_MODE_16GOB, 0,
        ])
        cmds += _inc(SUBCH_3D, 0x1538, [1])          # ZETA_ENABLE = 1
        cmds += _inc(SUBCH_3D, 0x1228, [self.w, self.h, 0x10001])  # ZETA_HORIZ/VERT/ARRAY
        cmds += _inc(SUBCH_3D, 0x179C, [0])          # ZETA_BASE_LAYER = 0
        cmds += _inc(SUBCH_3D, 0x0A00, [
            _f32(self.w * 0.5), _f32(-self.h * 0.5), _f32(0.5),
            _f32(self.w * 0.5), _f32(self.h * 0.5), _f32(0.5),
        ])
        cmds += _inc(SUBCH_3D, 0x0C00, [self.w << 16, self.h << 16])
        cmds += _inc(SUBCH_3D, 0x0E00, [1, self.w << 16, self.h << 16])
        # Clear Color + Depth (Z=1.0f, flags=0x3D: Z|R|G|B|A)
        cmds += _inc(SUBCH_3D, 0x0D80, [_f32(c) for c in clear_rgba])
        cmds += _inc(SUBCH_3D, 0x0D90, [_f32(1.0)])  # CLEAR_DEPTH = 1.0f
        cmds += _inc(SUBCH_3D, 0x19D0, [0x3D])       # CLEAR_BUFFERS (Z+RGBA)
        # Restore shared PGRAPH CODE_ADDRESS=FD_VA_CODE (safe after 0x90C0 Compute!)
        cmds += _inc(SUBCH_3D, 0x1608, [0, 0x20100000])
        cmds += _inc(SUBCH_3D, 0x021C, [0x1111])
        # Bind VP + FP shaders + 4 vertex attributes (64 B/vtx)
        cmds += _inc(SUBCH_3D, 0x2040, [0x11, self.vp_off])
        cmds += _inc(SUBCH_3D, 0x204C, [32])
        cmds += _inc(SUBCH_3D, 0x2140, [0x51, self.fp_off])
        cmds += _inc(SUBCH_3D, 0x214C, [20])
        cmds += _inc(SUBCH_3D, 0x1160, [
            0x38200000 | (0 << 7),   # Attr0: pos4
            0x38200000 | (16 << 7),  # Attr1: norm4
            0x38200000 | (32 << 7),  # Attr2: col4
            0x38200000 | (48 << 7),  # Attr3: uv4
        ])
        cmds += _inc(SUBCH_3D, 0x130C, [0x201])      # DEPTH_TEST_FUNC = LESS
        return cmds

    def _draw_obj_cmds(self, obj: dict, light: tuple, cam: tuple) -> list[int]:
        m = obj['mesh']
        v_end, i_end = m['v_va'] + m['v_bytes'] - 1, m['i_va'] + m['i_bytes'] - 1
        vp_cb = [_f32(x) for x in obj['mvp']] + [_f32(x) for x in obj['model']]
        fp_cb = [
            _f32(light[0]), _f32(light[1]), _f32(light[2]), _f32(obj.get('ambient', 0.16)),
            _f32(cam[0]), _f32(cam[1]), _f32(cam[2]), _f32(obj.get('diffuse', 0.84)),
            _f32(obj.get('specular', 0.65)), _f32(obj.get('tex_weight', 0.0)), _f32(obj.get('alpha', 1.0)), 0,
        ]
        cmds: list[int] = _inc(SUBCH_3D, 0x0110, [0])
        cmds += _inc(SUBCH_3D, 0x2380, [256, FD_VA_CB0_VP >> 32, FD_VA_CB0_VP & 0xFFFFFFFF, 0])
        cmds += _noninc(SUBCH_3D, 0x2390, vp_cb)
        cmds += _inc(SUBCH_3D, 0x2410, [0x01])       # CB_BIND(VP, 0)
        cmds += _inc(SUBCH_3D, 0x2380, [256, FD_VA_CB0_FP >> 32, FD_VA_CB0_FP & 0xFFFFFFFF, 0])
        cmds += _noninc(SUBCH_3D, 0x2390, fp_cb)
        cmds += _inc(SUBCH_3D, 0x2490, [0x01])       # CB_BIND(FP, 0)
        ts = obj.get('tex_slot', 0)
        cmds += _inc(SUBCH_3D, 0x2484, [(ts << 9) | 1])   # BIND_TIC(FP, unit 0)
        cmds += _inc(SUBCH_3D, 0x2480, [(ts << 12) | 1])  # BIND_TSC(FP, unit 0)
        blend = 1 if obj.get('blend', False) else 0
        cmds += _inc(SUBCH_3D, 0x12CC, [1 if obj.get('depth_test', True) else 0])
        cmds += _inc(SUBCH_3D, 0x12E8, [1 if obj.get('depth_write', not blend) else 0])
        cmds += _inc(SUBCH_3D, 0x1918, [1 if obj.get('cull', True) else 0])
        if blend:
            cmds += _inc(SUBCH_3D, 0x1340, [0x8006, 0x4302, 0x4303, 0x8006, 0x4001])
            cmds += _inc(SUBCH_3D, 0x1358, [0x4303, 1, 1])
        else:
            cmds += _inc(SUBCH_3D, 0x135C, [0, 0])
        cmds += _inc(SUBCH_3D, 0x1C00, [0x1000 | 64, m['v_va'] >> 32, m['v_va'] & 0xFFFFFFFF])
        cmds += _inc(SUBCH_3D, 0x1F00, [v_end >> 32, v_end & 0xFFFFFFFF])
        cmds += _inc(SUBCH_3D, 0x17C8, [
            m['i_va'] >> 32, m['i_va'] & 0xFFFFFFFF, i_end >> 32, i_end & 0xFFFFFFFF, 2,
        ])
        cmds += _inc(SUBCH_3D, 0x1618, [PRIM_TRIANGLES])
        cmds += _inc(SUBCH_3D, 0x17DC, [0, m['i_count']])
        cmds += _inc(SUBCH_3D, 0x1614, [0])
        return cmds

    def _detile_rt_to_linear_cmds(self) -> list[int]:
        cmds = _inc(SUBCH_3D, 0x1114, [0])           # WRCACHE_FLUSH
        cmds += _inc(SUBCH_3D, 0x0110, [0])          # SERIALIZE before M2MF read
        cmds += _inc(SUBCH_M2MF, 0x0204, [TILE_MODE_16GOB, self.pitch, self.h, 1, 0])
        cmds += _inc(SUBCH_M2MF, 0x0318, [self.pitch])
        cmds += _inc(SUBCH_M2MF, 0x030C, [self.rt_bl_va >> 32, self.rt_bl_va & 0xFFFFFFFF])
        cmds += _inc(SUBCH_M2MF, 0x0238, [self.fb_va >> 32, self.fb_va & 0xFFFFFFFF])
        cmds += _inc(SUBCH_M2MF, 0x0344, [0, 0])
        cmds += _inc(SUBCH_M2MF, 0x031C, [self.pitch, self.h])
        cmds += _inc(SUBCH_M2MF, 0x0300, [0x00100100])  # LINEAR_OUT | QUERY_SHORT (BL->Linear!)
        return cmds

    def render_scene(self, objects: list[dict], light: tuple = (0.45, 0.72, 0.53),
                     cam: tuple = (0.0, 1.35, 3.8),
                     clear_rgba: tuple = (0.03, 0.05, 0.11, 1.0),
                     detile: bool = True) -> int:
        cmds = self._begin_frame_cmds(clear_rgba)
        for obj in objects:
            cmds += self._draw_obj_cmds(obj, light, cam)
        cmds += _inc(SUBCH_3D, 0x1538, [0])          # leave ZETA cleanly disabled after frame
        cmds += _inc(SUBCH_3D, 0x12CC, [0])
        cmds += _inc(SUBCH_3D, 0x135C, [0, 0])
        cmds += _inc(SUBCH_3D, 0x1918, [0])
        if detile:
            cmds += self._detile_rt_to_linear_cmds()
        else:
            cmds += _inc(SUBCH_3D, 0x1114, [0])
        return self.gpu.push_raw(cmds)

    def read_rgba(self) -> bytes:
        return self.gpu.read_vram(self.fb_off, self.pitch * self.h)

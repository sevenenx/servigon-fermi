"""Hardware 0x9197 (FERMI_B) 3D Graphics Pipeline Engine for GF108M Silicon."""
import sys
sys.dont_write_bytecode = True

import struct
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fermi_sdk import FermiGPU, VRAMAllocator

SUBCH_3D = 1
RT_FORMAT_RGBA8_UNORM = 0x000000D5
RT_TILE_LINEAR = 0x00001000
PRIM_TRIANGLES = 4
FD_VA_CB0 = 0x20140000


def _f32(v: float) -> int:
    return struct.unpack('<I', struct.pack('<f', v))[0]


def _pb_inc(subch: int, method: int, vals: list[int]) -> list[int]:
    hdr = (1 << 29) | ((len(vals) & 0x1FFF) << 16) | ((subch & 7) << 13) | ((method >> 2) & 0xFFF)
    return [hdr] + vals


def _pb_noninc(subch: int, method: int, vals: list[int]) -> list[int]:
    hdr = (3 << 29) | ((len(vals) & 0x1FFF) << 16) | ((subch & 7) << 13) | ((method >> 2) & 0xFFF)
    return [hdr] + vals


class Fermi3D:
    """Pure-hardware 0x9197 3D renderer running directly on GF108M silicon."""

    def __init__(self, gpu: FermiGPU, alloc: VRAMAllocator, width: int = 640, height: int = 480) -> None:
        self.gpu = gpu
        self.alloc = alloc
        self.w = width
        self.h = height
        self.pitch = width * 4
        self.fb_off, self.fb_va = alloc.alloc(self.pitch * height, align=4096)
        self.vb_off, self.vb_va = alloc.alloc(4 * 1024 * 1024, align=256)
        self.vp_col_off = gpu.load_kernel('vp_color3d_sm21')
        self.vp_mvp_off = gpu.load_kernel('vp_mvp3d_sm21')
        self.fp_off = gpu.load_kernel('fp_color3d_sm21')

    def _rt_and_viewport_cmds(self) -> list[int]:
        cmds: list[int] = []
        cmds += _pb_inc(SUBCH_3D, 0x0FF4, [self.w << 16, self.h << 16])
        cmds += _pb_inc(SUBCH_3D, 0x0800, [
            self.fb_va >> 32, self.fb_va & 0xFFFFFFFF,
            self.pitch, self.h, RT_FORMAT_RGBA8_UNORM, RT_TILE_LINEAR, 1, 0, 0,
        ])
        cmds += _pb_inc(SUBCH_3D, 0x0A00, [
            _f32(self.w * 0.5), _f32(-self.h * 0.5), _f32(0.5),
            _f32(self.w * 0.5), _f32(self.h * 0.5), _f32(0.5),
        ])
        cmds += _pb_inc(SUBCH_3D, 0x0C00, [self.w << 16, self.h << 16])
        cmds += _pb_inc(SUBCH_3D, 0x0E00, [1, self.w << 16, self.h << 16])
        return cmds

    def clear(self, r: float, g: float, b: float, a: float = 1.0) -> int:
        cmds = self._rt_and_viewport_cmds()
        cmds += _pb_inc(SUBCH_3D, 0x0D80, [_f32(r), _f32(g), _f32(b), _f32(a)])
        cmds += _pb_inc(SUBCH_3D, 0x19D0, [0x3C])
        cmds += _pb_inc(SUBCH_3D, 0x1114, [0])
        return self.gpu.push_raw(cmds)

    def draw_triangles(self, verts: list[tuple],
                       clear_rgba: tuple[float, float, float, float] | None = None) -> int:
        """Render pre-transformed clip-space (x,y,z,w, r,g,b,a) vertices."""
        raw_vb = b''.join(struct.pack('<8f', *v) for v in verts)
        self.gpu.write_vram(self.vb_off, raw_vb)
        vb_end = self.vb_va + len(raw_vb) - 1
        cmds = self._rt_and_viewport_cmds()
        if clear_rgba is not None:
            cmds += _pb_inc(SUBCH_3D, 0x0D80, [_f32(c) for c in clear_rgba])
            cmds += _pb_inc(SUBCH_3D, 0x19D0, [0x3C])
        cmds += _pb_inc(SUBCH_3D, 0x2040, [0x11, self.vp_col_off])
        cmds += _pb_inc(SUBCH_3D, 0x204C, [16])
        cmds += _pb_inc(SUBCH_3D, 0x2140, [0x51, self.fp_off])
        cmds += _pb_inc(SUBCH_3D, 0x214C, [16])
        cmds += _pb_inc(SUBCH_3D, 0x1C00, [0x1000 | 32, self.vb_va >> 32, self.vb_va & 0xFFFFFFFF])
        cmds += _pb_inc(SUBCH_3D, 0x1F00, [vb_end >> 32, vb_end & 0xFFFFFFFF])
        cmds += _pb_inc(SUBCH_3D, 0x1160, [0x38200000 | (0 << 7), 0x38200000 | (16 << 7)])
        cmds += _pb_inc(SUBCH_3D, 0x1618, [PRIM_TRIANGLES])
        cmds += _pb_inc(SUBCH_3D, 0x0D74, [0, len(verts)])
        cmds += _pb_inc(SUBCH_3D, 0x1614, [0])
        cmds += _pb_inc(SUBCH_3D, 0x1114, [0])
        return self.gpu.push_raw(cmds)

    def upload_mesh(self, verts12f: list[tuple]) -> tuple[int, int]:
        """Upload static 3D mesh (pos4+norm4+col4 = 48B/vtx) ONCE to VRAM -> (count, byte_len)."""
        raw = b''.join(struct.pack('<12f', *v) for v in verts12f)
        self.gpu.write_vram(self.vb_off, raw)
        return len(verts12f), len(raw)

    def draw_mesh_mvp(self, vtx_count: int, vtx_bytes: int, mvp16: list[float],
                      light: tuple[float, float, float, float, float] = (0.45, 0.70, 0.55, 0.18, 0.85),
                      clear_rgba: tuple[float, float, float, float] | None = (0.04, 0.07, 0.13, 1.0)) -> int:
        """GPU-transformed 4x4 MVP + GPU-lit 3D mesh render (ZERO vertex re-upload!)."""
        vb_end = self.vb_va + vtx_bytes - 1
        cb_words = [_f32(v) for v in mvp16] + [_f32(v) for v in light]
        cmds = self._rt_and_viewport_cmds()
        if clear_rgba is not None:
            cmds += _pb_inc(SUBCH_3D, 0x0D80, [_f32(c) for c in clear_rgba])
            cmds += _pb_inc(SUBCH_3D, 0x19D0, [0x3C])
        # Upload 4x4 MVP + light directly into 3D CB0 & bind to VP stage (0x2410)
        cmds += _pb_inc(SUBCH_3D, 0x2380, [256, FD_VA_CB0 >> 32, FD_VA_CB0 & 0xFFFFFFFF, 0])
        cmds += _pb_noninc(SUBCH_3D, 0x2390, cb_words)
        cmds += _pb_inc(SUBCH_3D, 0x2410, [0x01])  # CB_BIND(VP, idx=0, valid=1)
        cmds += _pb_inc(SUBCH_3D, 0x2040, [0x11, self.vp_mvp_off])
        cmds += _pb_inc(SUBCH_3D, 0x204C, [28])
        cmds += _pb_inc(SUBCH_3D, 0x2140, [0x51, self.fp_off])
        cmds += _pb_inc(SUBCH_3D, 0x214C, [16])
        cmds += _pb_inc(SUBCH_3D, 0x1C00, [0x1000 | 48, self.vb_va >> 32, self.vb_va & 0xFFFFFFFF])
        cmds += _pb_inc(SUBCH_3D, 0x1F00, [vb_end >> 32, vb_end & 0xFFFFFFFF])
        cmds += _pb_inc(SUBCH_3D, 0x1160, [
            0x38200000 | (0 << 7),   # Attr0: pos4 @ +0
            0x38200000 | (16 << 7),  # Attr1: norm4 @ +16
            0x38200000 | (32 << 7),  # Attr2: col4 @ +32
        ])
        cmds += _pb_inc(SUBCH_3D, 0x1918, [1])  # Hardware back-face culling ON!
        cmds += _pb_inc(SUBCH_3D, 0x1618, [PRIM_TRIANGLES])
        cmds += _pb_inc(SUBCH_3D, 0x0D74, [0, vtx_count])
        cmds += _pb_inc(SUBCH_3D, 0x1614, [0])
        cmds += _pb_inc(SUBCH_3D, 0x1918, [0])
        cmds += _pb_inc(SUBCH_3D, 0x1114, [0])
        return self.gpu.push_raw(cmds)

    def read_rgba(self) -> bytes:
        return self.gpu.read_vram(self.fb_off, self.pitch * self.h)

    def save_ppm(self, path: Path, rgba: bytes | None = None) -> None:
        buf = rgba if rgba is not None else self.read_rgba()
        rgb = bytearray(self.w * self.h * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = buf[0::4], buf[1::4], buf[2::4]
        path.write_bytes(f'P6\n{self.w} {self.h}\n255\n'.encode() + bytes(rgb))

"""Indexed 3D Geometry, Procedural RGBA8 Textures, Matrix Math & PNG Saver for Gate 1."""
import sys
sys.dont_write_bytecode = True

import math
import struct
import zlib
from pathlib import Path


def mat4_mul(a: list[float], b: list[float]) -> list[float]:
    return [sum(a[r * 4 + k] * b[k * 4 + c] for k in range(4)) for r in range(4) for c in range(4)]


def mat4_ident() -> list[float]:
    return [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0]


def mat4_translate(tx: float, ty: float, tz: float) -> list[float]:
    return [1.0, 0.0, 0.0, tx, 0.0, 1.0, 0.0, ty, 0.0, 0.0, 1.0, tz, 0.0, 0.0, 0.0, 1.0]


def mat4_rot_xy(rx: float, ry: float) -> list[float]:
    cx, sx, cy, sy = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry)
    mx = [1.0, 0.0, 0.0, 0.0, 0.0, cx, -sx, 0.0, 0.0, sx, cx, 0.0, 0.0, 0.0, 0.0, 1.0]
    my = [cy, 0.0, sy, 0.0, 0.0, 1.0, 0.0, 0.0, -sy, 0.0, cy, 0.0, 0.0, 0.0, 0.0, 1.0]
    return mat4_mul(mx, my)


def mat4_look_at(eye: tuple, center: tuple, up: tuple = (0.0, 1.0, 0.0)) -> list[float]:
    fx, fy, fz = center[0] - eye[0], center[1] - eye[1], center[2] - eye[2]
    fl = math.sqrt(fx * fx + fy * fy + fz * fz)
    fx, fy, fz = fx / fl, fy / fl, fz / fl
    sx, sy, sz = fy * up[2] - fz * up[1], fz * up[0] - fx * up[2], fx * up[1] - fy * up[0]
    sl = math.sqrt(sx * sx + sy * sy + sz * sz)
    sx, sy, sz = sx / sl, sy / sl, sz / sl
    ux, uy, uz = sy * fz - sz * fy, sz * fx - sx * fz, sx * fy - sy * fx
    return [
        sx, sy, sz, -(sx * eye[0] + sy * eye[1] + sz * eye[2]),
        ux, uy, uz, -(ux * eye[0] + uy * eye[1] + uz * eye[2]),
        -fx, -fy, -fz, (fx * eye[0] + fy * eye[1] + fz * eye[2]),
        0.0, 0.0, 0.0, 1.0,
    ]


def mat4_perspective(fov_deg: float, aspect: float, near: float, far: float) -> list[float]:
    f = 1.0 / math.tan(math.radians(fov_deg) * 0.5)
    return [
        f / aspect, 0.0, 0.0, 0.0,
        0.0, f, 0.0, 0.0,
        0.0, 0.0, (far + near) / (near - far), (2.0 * far * near) / (near - far),
        0.0, 0.0, -1.0, 0.0,
    ]


def make_checker_texture(w: int = 256, h: int = 256, cells: int = 8) -> bytes:
    """High-contrast procedural marble/checkerboard RGBA8 texture for HW TEX verification."""
    buf = bytearray(w * h * 4)
    cs = w // cells
    for y in range(h):
        for x in range(w):
            chk = ((x // cs) ^ (y // cs)) & 1
            ring = int(22 * math.sin((x + y) * 0.09))
            if chk:
                r, g, b = min(255, max(0, 235 + ring)), min(255, max(0, 210 + ring)), min(255, max(0, 175 + ring))
            else:
                r, g, b = min(255, max(0, 32 + ring)), min(255, max(0, 88 + ring)), min(255, max(0, 148 + ring))
            off = (y * w + x) * 4
            buf[off:off + 4] = bytes((r, g, b, 255))
    return bytes(buf)


def make_indexed_plane(size: float = 3.2, y: float = -1.05, uv_rep: float = 3.0) -> tuple[list[tuple], list[int]]:
    s = size
    verts = [
        (-s, y,  s, 1.0,  0.0, 1.0, 0.0, 0.0,  1.0, 1.0, 1.0, 1.0,  0.0,    0.0,    0.0, 0.0),
        ( s, y,  s, 1.0,  0.0, 1.0, 0.0, 0.0,  1.0, 1.0, 1.0, 1.0,  uv_rep, 0.0,    0.0, 0.0),
        ( s, y, -s, 1.0,  0.0, 1.0, 0.0, 0.0,  1.0, 1.0, 1.0, 1.0,  uv_rep, uv_rep, 0.0, 0.0),
        (-s, y, -s, 1.0,  0.0, 1.0, 0.0, 0.0,  1.0, 1.0, 1.0, 1.0,  0.0,    uv_rep, 0.0, 0.0),
    ]
    return verts, [0, 1, 2, 0, 2, 3]


def make_indexed_torus(nu: int = 48, nv: int = 24, R: float = 0.88, r: float = 0.34) -> tuple[list[tuple], list[int]]:
    verts: list[tuple] = []
    for i in range(nu + 1):
        u = 2.0 * math.pi * i / nu
        cu, su = math.cos(u), math.sin(u)
        for j in range(nv + 1):
            v = 2.0 * math.pi * j / nv
            cv, sv = math.cos(v), math.sin(v)
            px, py, pz = (R + r * cv) * cu, r * sv, (R + r * cv) * su
            nx, ny, nz = cv * cu, sv, cv * su
            cr = 0.55 + 0.40 * math.cos(u)
            cg = 0.50 + 0.35 * math.sin(u + 1.4)
            cb = 0.60 + 0.35 * math.sin(v + 2.4)
            verts.append((px, py, pz, 1.0, nx, ny, nz, 0.0, cr, cg, cb, 1.0, 4.0 * i / nu, 2.0 * j / nv, 0.0, 0.0))
    idx: list[int] = []
    stride = nv + 1
    for i in range(nu):
        for j in range(nv):
            a, b, c, d = i * stride + j, (i + 1) * stride + j, (i + 1) * stride + j + 1, i * stride + j + 1
            idx += [a, b, c, a, c, d]
    return verts, idx


def make_indexed_sphere(lat: int = 24, lon: int = 36, rad: float = 0.58,
                        col: tuple = (0.95, 0.32, 0.18, 1.0)) -> tuple[list[tuple], list[int]]:
    verts: list[tuple] = []
    for i in range(lat + 1):
        th = math.pi * i / lat
        st, ct = math.sin(th), math.cos(th)
        for j in range(lon + 1):
            ph = 2.0 * math.pi * j / lon
            nx, ny, nz = st * math.cos(ph), ct, st * math.sin(ph)
            verts.append((rad * nx, rad * ny, rad * nz, 1.0, nx, ny, nz, 0.0,
                          col[0], col[1], col[2], col[3], j / lon, i / lat, 0.0, 0.0))
    idx: list[int] = []
    stride = lon + 1
    for i in range(lat):
        for j in range(lon):
            a, b, c, d = i * stride + j, (i + 1) * stride + j, (i + 1) * stride + j + 1, i * stride + j + 1
            idx += [a, b, c, a, c, d]
    return verts, idx


def make_indexed_cube(half: float = 0.62, col: tuple = (0.18, 0.85, 0.98, 0.48)) -> tuple[list[tuple], list[int]]:
    s = half
    faces = [
        ((0, 0, 1),  [(-s, -s, s), (s, -s, s), (s, s, s), (-s, s, s)]),
        ((0, 0, -1), [(s, -s, -s), (-s, -s, -s), (-s, s, -s), (s, s, -s)]),
        ((1, 0, 0),  [(s, -s, s), (s, -s, -s), (s, s, -s), (s, s, s)]),
        ((-1, 0, 0), [(-s, -s, -s), (-s, -s, s), (-s, s, s), (-s, s, -s)]),
        ((0, 1, 0),  [(-s, s, s), (s, s, s), (s, s, -s), (-s, s, -s)]),
        ((0, -1, 0), [(-s, -s, -s), (s, -s, -s), (s, -s, s), (-s, -s, s)]),
    ]
    uvs = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
    verts, idx = [], []
    for n, pts in faces:
        base = len(verts)
        for p, uv in zip(pts, uvs):
            verts.append((p[0], p[1], p[2], 1.0, n[0], n[1], n[2], 0.0,
                          col[0], col[1], col[2], col[3], uv[0], uv[1], 0.0, 0.0))
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    return verts, idx


def save_png_rgba(path: Path, width: int, height: int, rgba: bytes) -> None:
    """Zero-dependency pure-Python PNG writer (RGB24) for verified visual evidence."""
    def _chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = bytearray()
    stride = width * 4
    for y in range(height):
        rows.append(0)
        row = rgba[y * stride:(y + 1) * stride]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = row[0::4], row[1::4], row[2::4]
        rows += rgb
    ihdr = struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n' + _chunk(b'IHDR', ihdr) + _chunk(b'IDAT', zlib.compress(bytes(rows), 6)) + _chunk(b'IEND', b'')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)

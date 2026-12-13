"""Procedural 3D meshes & 4x4 perspective MVP math for GF108M 0x9197 hardware 3D."""
import sys
sys.dont_write_bytecode = True

import math


def make_mvp(aspect: float, yaw: float, pitch: float, dist: float = 3.8,
             fov_deg: float = 48.0) -> list[float]:
    """Row-major 4x4 Perspective * Translate(0,0,-dist) * RotX(pitch) * RotY(yaw)."""
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    f = 1.0 / math.tan(math.radians(fov_deg) * 0.5)
    zn, zf = 0.2, 50.0
    a, b = (zf + zn) / (zn - zf), (2.0 * zf * zn) / (zn - zf)
    # Model-View rows (rotate Y then X, then translate Z by -dist)
    mv = [
        [cy,      0.0,  sy,      0.0],
        [sp * sy, cp,  -sp * cy, 0.0],
        [-cp * sy, sp,  cp * cy, -dist],
        [0.0,     0.0,  0.0,     1.0],
    ]
    # Multiply P * MV (row-major 16 floats matching vp_mvp3d_sm21 CB0[0x00..0x3C])
    fx = f / aspect
    return [
        fx * mv[0][0], fx * mv[0][1], fx * mv[0][2], fx * mv[0][3],
        f * mv[1][0],  f * mv[1][1],  f * mv[1][2],  f * mv[1][3],
        a * mv[2][0],  a * mv[2][1],  a * mv[2][2],  a * mv[2][3] + b,
        -mv[2][0],     -mv[2][1],     -mv[2][2],     -mv[2][3],
    ]


def build_torus_mesh(seg_u: int = 48, seg_v: int = 32, R: float = 1.15,
                     r: float = 0.45) -> list[tuple]:
    """Build smooth shaded 3D Torus (seg_u*seg_v*2 triangles, 48B/vtx: pos4+norm4+col4)."""
    def pt(iu: int, iv: int) -> tuple:
        u = (iu % seg_u) * (2.0 * math.pi / seg_u)
        v = (iv % seg_v) * (2.0 * math.pi / seg_v)
        cu, su, cv, sv = math.cos(u), math.sin(u), math.cos(v), math.sin(v)
        x = (R + r * cv) * cu
        y = r * sv
        z = (R + r * cv) * su
        nx, ny, nz = cv * cu, sv, cv * su
        # Rich metallic cyan-gold-magenta gradient around torus rings
        cr = 0.25 + 0.70 * (0.5 + 0.5 * math.sin(u))
        cg = 0.35 + 0.60 * (0.5 + 0.5 * math.cos(u + v))
        cb = 0.55 + 0.45 * (0.5 + 0.5 * math.cos(u - 1.2))
        return (x, y, z, 1.0, nx, ny, nz, 0.0, cr, cg, cb, 1.0)

    verts: list[tuple] = []
    for iu in range(seg_u):
        for iv in range(seg_v):
            p00, p10 = pt(iu, iv), pt(iu + 1, iv)
            p11, p01 = pt(iu + 1, iv + 1), pt(iu, iv + 1)
            verts.extend((p00, p01, p11, p00, p11, p10))
    return verts

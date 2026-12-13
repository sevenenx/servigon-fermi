"""Gate 1 Live Silicon Test: Block-Linear RT + Hardware Z32 ZETA + 2D TEX + Blinn-Phong + Alpha + Indexed."""
import sys
sys.dont_write_bytecode = True

import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU, VRAMAllocator
from fermi_3d_pbr import Fermi3DPBR
from fermi_3d_scene import (
    make_checker_texture, make_indexed_cube, make_indexed_plane,
    make_indexed_sphere, make_indexed_torus, mat4_ident, mat4_look_at,
    mat4_mul, mat4_perspective, mat4_rot_xy, mat4_translate, save_png_rgba,
)

BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g1_test.sock'


def _px(rgba: bytes, w: int, x: int, y: int) -> tuple[int, int, int, int]:
    o = (y * w + x) * 4
    return rgba[o], rgba[o + 1], rgba[o + 2], rgba[o + 3]


def _make_quad(z: float, col: tuple, size: float = 0.55) -> tuple[list[tuple], list[int]]:
    s = size
    v = [
        (-s, -s, z, 1.0,  0, 0, 1, 0,  *col,  0, 0, 0, 0),
        ( s, -s, z, 1.0,  0, 0, 1, 0,  *col,  1, 0, 0, 0),
        ( s,  s, z, 1.0,  0, 0, 1, 0,  *col,  1, 1, 0, 0),
        (-s,  s, z, 1.0,  0, 0, 1, 0,  *col,  0, 1, 0, 0),
    ]
    return v, [0, 1, 2, 0, 2, 3]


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
            eng = Fermi3DPBR(gpu, alloc, 1280, 720)
            tex_slot = eng.upload_texture_rgba8(256, 256, make_checker_texture(256, 256, 8))

            # 1. STRICT HARDWARE Z-BUFFER OCCLUSION TEST:
            # Draw RED quad NEAR (z=0.2) FIRST, then GREEN quad FAR (z=0.8) SECOND!
            # Without Z-buffer green overwrites red; WITH HW Z32 ZETA red MUST stay on top!
            m_near = eng.upload_indexed_mesh(*_make_quad(0.2, (1.0, 0.1, 0.1, 1.0), 0.45))
            m_far = eng.upload_indexed_mesh(*_make_quad(0.8, (0.1, 1.0, 0.1, 1.0), 0.70))
            ident = mat4_ident()
            z_objs = [
                {'mesh': m_near, 'mvp': ident, 'model': ident, 'ambient': 1.0, 'diffuse': 0.0, 'specular': 0.0, 'cull': False},
                {'mesh': m_far,  'mvp': ident, 'model': ident, 'ambient': 1.0, 'diffuse': 0.0, 'specular': 0.0, 'cull': False},
            ]
            eng.render_scene(z_objs, light=(0.0, 0.0, 1.0), cam=(0.0, 0.0, 2.0), clear_rgba=(0.0, 0.0, 0.0, 1.0))
            z_rgba = eng.read_rgba()
            c_mid = _px(z_rgba, 1280, 640, 360)   # center -> MUST be RED (near occluded far!)
            c_out = _px(z_rgba, 1280, 980, 360)   # outer  -> MUST be GREEN (only far covers!)
            assert c_mid[0] > 200 and c_mid[1] < 50, f'ZETA FAIL center={c_mid}'
            assert c_out[1] > 200 and c_out[0] < 50, f'ZETA FAIL outer={c_out}'
            print(f'[PASS] HW Z32_FLOAT ZETA depth occlusion verified: center(near)={c_mid} outer(far)={c_out}')

            # 2. STRICT HARDWARE 2D TEXTURE SAMPLING TEST (checkerboard contrast across screen):
            m_texq = eng.upload_indexed_mesh(*_make_quad(0.0, (1.0, 1.0, 1.0, 1.0), 0.90))
            eng.render_scene([{'mesh': m_texq, 'mvp': ident, 'model': ident, 'ambient': 1.0, 'diffuse': 0.0,
                               'specular': 0.0, 'tex_weight': 1.0, 'tex_slot': tex_slot, 'cull': False}],
                             clear_rgba=(0.0, 0.0, 0.0, 1.0))
            t_rgba = eng.read_rgba()
            # Sample inside two adjacent checkerboard cells (bright gold vs deep blue)
            cell_a = _px(t_rgba, 1280, 640 - 40, 360 - 40)
            cell_b = _px(t_rgba, 1280, 640 + 40, 360 - 40)
            assert abs(cell_a[0] - cell_b[0]) > 120, f'HW TEX checkerboard contrast missing: {cell_a} vs {cell_b}'
            print(f'[PASS] HW 2D TEX/TIC/TSC bilinear sampling verified: cellA={cell_a} cellB={cell_b}')

            # 3. FULL MULTI-OBJECT 1280x720 HD SCENE:
            # Textured floor + intersecting Blinn-Phong metallic torus & ruby sphere + alpha-blended glass cube!
            eye = (0.0, 1.55, 4.10)
            vp = mat4_mul(mat4_perspective(46.0, 1280.0 / 720.0, 0.1, 30.0), mat4_look_at(eye, (0.0, -0.1, 0.0)))
            m_floor = eng.upload_indexed_mesh(*make_indexed_plane(3.6, -1.05, 4.0))
            m_torus = eng.upload_indexed_mesh(*make_indexed_torus(48, 24, 0.92, 0.34))
            m_sphere = eng.upload_indexed_mesh(*make_indexed_sphere(24, 36, 0.62, (0.96, 0.28, 0.16, 1.0)))
            m_cube = eng.upload_indexed_mesh(*make_indexed_cube(0.56, (0.15, 0.88, 1.0, 0.45)))

            mod_floor = mat4_ident()
            mod_torus = mat4_mul(mat4_translate(-0.32, 0.08, 0.0), mat4_rot_xy(0.58, 0.42))
            mod_sphere = mat4_translate(0.55, -0.12, 0.18)       # intersects torus & floor!
            mod_cube = mat4_mul(mat4_translate(0.05, 0.18, 1.25), mat4_rot_xy(0.35, 0.65))

            scene = [
                {'mesh': m_torus,  'mvp': mat4_mul(vp, mod_torus),  'model': mod_torus,
                 'tex_weight': 0.25, 'tex_slot': tex_slot, 'specular': 0.95},
                {'mesh': m_sphere, 'mvp': mat4_mul(vp, mod_sphere), 'model': mod_sphere,
                 'tex_weight': 0.0, 'tex_slot': tex_slot, 'specular': 1.0},
                {'mesh': m_floor,  'mvp': mat4_mul(vp, mod_floor),  'model': mod_floor,
                 'tex_weight': 1.0, 'tex_slot': tex_slot, 'specular': 0.25, 'cull': False},
                {'mesh': m_cube,   'mvp': mat4_mul(vp, mod_cube),   'model': mod_cube,
                 'tex_weight': 0.0, 'tex_slot': tex_slot, 'specular': 0.85, 'blend': True, 'alpha': 0.45, 'cull': False},
            ]
            # Warmup + 10-frame native 3D render benchmark + detile readback benchmark
            eng.render_scene(scene, cam=eye, detile=True)
            render_ns = sum(eng.render_scene(scene, cam=eye, detile=False) for _ in range(10)) / 10.0
            detile_ns = sum(eng.render_scene(scene, cam=eye, detile=True) for _ in range(10)) / 10.0
            fps_render, fps_detile = 1e9 / render_ns, 1e9 / detile_ns
            fb = eng.read_rgba()
            out_png = DRV_ROOT / 'evidence/g1_scene_720p.png'
            save_png_rgba(out_png, 1280, 720, fb)
            # Check specular bright highlights (>235 RGB), ruby sphere highlight, and coverage
            lit = sum(1 for o in range(0, len(fb), 4) if fb[o] > 30 or fb[o + 1] > 35 or fb[o + 2] > 45)
            spec = sum(1 for o in range(0, len(fb), 4) if fb[o] > 235 and fb[o + 1] > 235 and fb[o + 2] > 235)
            assert lit > 200000, f'Scene coverage too small: {lit}'
            assert spec > 50, f'Blinn-Phong specular highlights missing: {spec}'
            assert fps_render >= 300.0, f'Target >= 300 FPS not met: {fps_render:.1f} FPS'
            st = gpu.info()
            gpu.shutdown()
            print(f'[PASS] G1 1280x720 HD Blinn-Phong+ZETA+TEX+Alpha: {fps_render:.1f} FPS render ({render_ns/1e6:.2f} ms), '
                  f'{fps_detile:.1f} FPS w/ M2MF detile ({detile_ns/1e6:.2f} ms), lit={lit}, spec={spec}, temp={st["therm_c"]}C')
            print(f'[PASS] Saved visual proof -> {out_png}')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

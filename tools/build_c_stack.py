"""Unified Native C Stack Builder for Fermi-Servigon v1.0 (-Werror, 0 RWX)."""
import sys
sys.dont_write_bytecode = True

import json
import subprocess
from pathlib import Path
from fasm2_pic_build import build_fasm2_so, build_fasm2_exe

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
CSRC = DRV_ROOT / 'csrc'
LIBS = DRV_ROOT / 'src' / 'libs'
INC = DRV_ROOT / 'include'
XDG_XML = '/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml'
CFLAGS = ['-O2', '-Wall', '-Wextra', '-Werror', f'-I{INC}', f'-I{CSRC}', f'-DFERMI_DEFAULT_DIST_DIR="{DIST}"']
LDFLAGS_NOEXEC = ['-Wl,-z,noexecstack']


def _run(cmd: list[str]) -> None:
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'Build failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')


def _check_no_rwx(elf: Path) -> None:
    r = subprocess.run(['readelf', '-lW', str(elf)], capture_output=True, text=True, check=True)
    if ' RWE ' in r.stdout:
        raise RuntimeError(f'RWX PT_LOAD/GNU_STACK detected in {elf}')


def _symlink(link: Path, target: str) -> None:
    if link.is_symlink() or link.exists():
        link.unlink()
    link.symlink_to(target)


def build_all() -> list[Path]:
    DROPIN = DIST / 'dropin'
    DIST.mkdir(parents=True, exist_ok=True)
    DROPIN.mkdir(parents=True, exist_ok=True)
    built: list[Path] = []

    # 1. Core libfermi.so (100% Pure FASM2 Core + 100% Pure FASM2 Shader Compiler v5 — 0 C!)
    libfermi = DIST / 'libfermi.so'
    core_asms = [LIBS / 'core' / f'libfermi_{m}.asm' for m in
                 ('ipc', 'ring0', 'shm', 'vram', '3d', '3d_ext', 'tex_adv', '3d_adv', 'disp', 'gtt', 'prime', 'v51', 'v51_perf', 'v61')]
    sc_asms = [LIBS / 'sc' / f'{m}.asm' for m in (
        'fermi_glsl_lex', 'fermi_glsl_builtin', 'fermi_glsl_expr',
        'fermi_glsl_stmt', 'fermi_glsl_cfg', 'fermi_glsl_v5_math',
        'fermi_glsl_v5_lang', 'fermi_glsl_v5_stages',
        'vk_spirv_sm21', 'vk_spirv_gfx')]
    build_fasm2_so(libfermi, core_asms + sc_asms, ['-lm', '-ldl'],
                   include_dirs=[LIBS / 'core', LIBS / 'sc'])
    built.append(libfermi)
    from gen_uapi_dist import emit_dist_uapi
    emit_dist_uapi(DRV_ROOT)

    libcuda = DROPIN / 'libcuda.so.1'
    build_fasm2_so(libcuda, [LIBS / 'libcuda_fermi.asm', LIBS / 'libcuda_ext.asm'],
                   [f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}', '-lfermi'], soname='libcuda.so.1')
    _symlink(DROPIN / 'libcuda.so', 'libcuda.so.1')
    _symlink(DIST / 'libcuda_fermi.so', 'dropin/libcuda.so.1')
    built.append(libcuda)

    # 2. 100% Pure FASM2 Khronos Vulkan 1.1+ WSI ICD + manifest + OpenGL ES 2.0 / EGL 1.4
    libvk = DIST / 'libvulkan_fermi.so'
    vk_asms = [LIBS / 'vk' / f'vk_fermi_{m}.asm' for m in
               ('core', 'mem', 'game', 'dxvk', 'cmd', 'wsi')]
    build_fasm2_so(libvk, vk_asms,
                   [f'-L{DIST}', f'-Wl,-rpath,{DIST}', '-lfermi', '-lwayland-client', '-lX11', '-lXext'],
                   include_dirs=[LIBS / 'vk'])
    built.append(libvk)

    (DIST / 'fermi_icd.json').write_text(json.dumps({
        'file_format_version': '1.0.0',
        'ICD': {'library_path': str(libvk.resolve()), 'api_version': '1.1.0'},
    }, indent=2) + '\n')

    libegl = DROPIN / 'libEGL.so.1'
    build_fasm2_so(libegl, [LIBS / 'egl' / 'libegl_fermi.asm', LIBS / 'egl' / 'libegl_gbm_ext.asm'],
                   [f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}', '-lfermi', '-lX11', '-lXext',
                    '-lwayland-client', '-ldl'], soname='libEGL.so.1', include_dirs=[LIBS / 'egl'])
    _symlink(DROPIN / 'libEGL.so', 'libEGL.so.1')
    _symlink(DIST / 'libEGL_fermi.so', 'dropin/libEGL.so.1')
    built.append(libegl)

    libwlegl = DROPIN / 'libwayland-egl.so.1'
    build_fasm2_so(libwlegl, [LIBS / 'egl' / 'libwayland_egl_fermi.asm'],
                   [], soname='libwayland-egl.so.1', include_dirs=[LIBS / 'egl'])
    _symlink(DROPIN / 'libwayland-egl.so', 'libwayland-egl.so.1')
    built.append(libwlegl)

    libgl = DROPIN / 'libGLESv2.so.2'
    build_fasm2_so(libgl, [LIBS / 'gles2' / 'libgles2_fermi.asm', LIBS / 'gles2' / 'libgles2_prog.asm',
                           LIBS / 'gles2' / 'libgles2_draw.asm'],
                   [f'-L{DIST}', f'-L{DROPIN}', f'-Wl,-rpath,{DIST}:{DROPIN}', '-lfermi', '-lEGL'],
                   soname='libGLESv2.so.2', include_dirs=[LIBS / 'gles2'])
    _symlink(DROPIN / 'libGLESv2.so', 'libGLESv2.so.2')
    _symlink(DIST / 'libGLESv2_fermi.so', 'dropin/libGLESv2.so.2')
    built.append(libgl)

    libgl_desk = DROPIN / 'libGL.so.1'
    gl_asms = [LIBS / 'gl' / f'libgl{s}.asm' for s in
               ('x_fermi', '_ffp', '_imm', '_core33', '_prog33', '_fbo33', '_core45')]
    build_fasm2_so(libgl_desk, gl_asms,
                   [f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}', '-lfermi', '-lX11', '-lXext', '-ldl', '-lm'],
                   soname='libGL.so.1', include_dirs=[LIBS / 'gl'])
    _symlink(DROPIN / 'libGL.so', 'libGL.so.1')
    built.append(libgl_desk)

    # 3. Pure FASM2 fermi-smi + Native C verification harnesses
    built.append(build_fasm2_exe(DIST / 'fermi-smi', [LIBS / 'fermi_smi.asm'],
                                 [f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}', '-lfermi']))
    for name, src, libs in [
        ('fermi_turbo_bench', 'fermi_turbo_bench.c', ['-lfermi', '-lcuda_fermi', '-ldl', '-lm']),
        ('m2_shader_test', 'm2_shader_test.c', ['-lfermi', '-lm']),
        ('d4_shader_cfg_test', 'd4_shader_cfg_test.c', ['-lfermi', '-lm']),
        ('d5_hw_features_test', 'd5_hw_features_test.c', ['-lfermi', '-lm']),
        ('c_bench_fermi', 'c_bench_fermi.c', ['-lfermi', '-lm']),
        ('c_cuda_demo', 'c_cuda_demo.c', ['-lcuda_fermi', '-lm']),
        ('vk_fermi_demo', 'vk_fermi_demo.c', ['-ldl', '-lm']),
        ('gles2_fermi_demo', 'gles2_fermi_demo.c', ['-lEGL_fermi', '-lGLESv2_fermi', '-lm']),
    ]:
        out = DIST / name
        _run(['gcc', *CFLAGS, str(CSRC / src), f'-L{DIST}', f'-L{DROPIN}', f'-Wl,-rpath,{DIST}:{DROPIN}',
              *LDFLAGS_NOEXEC, *libs, '-o', str(out)])
        built.append(out)

    # Standard unmodified drop-in ES2 gears+FBO & classic glxgears (NO -lfermi, NO dropin rpath!)
    es2gears = DIST / 'es2gears_dropin'
    _run(['gcc', *CFLAGS, str(CSRC / 'es2gears_dropin.c'), *LDFLAGS_NOEXEC,
          '-lEGL', '-lGLESv2', '-lX11', '-lm', '-o', str(es2gears)])
    built.append(es2gears)

    glxgears = DIST / 'glxgears_std'
    _run(['gcc', *CFLAGS, str(CSRC / 'glxgears_std.c'), *LDFLAGS_NOEXEC,
          '-lGL', '-lX11', '-lm', '-o', str(glxgears)])
    built.append(glxgears)

    gl33demo = DIST / 'gl33_engine_demo'
    _run(['gcc', *CFLAGS, str(CSRC / 'gl33_engine_demo.c'), *LDFLAGS_NOEXEC,
          '-lGL', '-lX11', '-lm', '-o', str(gl33demo)])
    built.append(gl33demo)

    fdisp = DIST / 'fermi-display'
    disp_asms = [LIBS / 'apps' / f'fermi_{m}.asm' for m in
                 ('display', 'disp_dcb', 'disp_aux', 'disp_dp', 'disp_evo')]
    build_fasm2_exe(fdisp, disp_asms, [f'-L{DIST}', f'-Wl,-rpath,{DIST}', '-lfermi'],
                    include_dirs=[LIBS / 'apps'])
    built.append(fdisp)

    # 4. Real-Time Wayland wl_shm + X11 XShm 3D Presenter (100% Pure FASM2 fermi-viewer!)
    viewer = DIST / 'fermi-viewer'
    viewer_asms = [LIBS / 'apps' / f'fermi_viewer{s}.asm' for s in ('', '_wl', '_x11')]
    build_fasm2_exe(viewer, viewer_asms,
                    [f'-L{DIST}', f'-Wl,-rpath,{DIST}', '-lfermi', '-lwayland-client', '-lX11', '-lXext', '-lm'],
                    include_dirs=[LIBS / 'apps'])
    built.append(viewer)

    # Wayland xdg-shell protocol object ONLY for unmodified C drop-in test harnesses (vkcube_wsi, vk_game_demo, k5)
    gen = Path('/tmp/fermi_wl_gen')
    gen.mkdir(parents=True, exist_ok=True)
    xdg_h, xdg_c, xdg_o = gen / 'xdg-shell-client-protocol.h', gen / 'xdg-shell-client-protocol.c', gen / 'xdg-shell-client-protocol.o'
    _run(['wayland-scanner', 'client-header', XDG_XML, str(xdg_h)])
    _run(['wayland-scanner', 'private-code', XDG_XML, str(xdg_c)])
    _run(['gcc', '-O2', '-c', str(xdg_c), '-o', str(xdg_o)])

    vkcube = DIST / 'vkcube_wsi'
    _run(['gcc', *CFLAGS, f'-I{gen}',
          str(CSRC / 'vkcube_wsi.c'), str(xdg_o),
          *LDFLAGS_NOEXEC, '-lwayland-client', '-ldl', '-lm', '-o', str(vkcube)])
    built.append(vkcube)

    vkgame = DIST / 'vk_game_demo'
    _run(['gcc', *CFLAGS, f'-I{gen}',
          str(CSRC / 'vk_game_demo.c'), str(xdg_o),
          *LDFLAGS_NOEXEC, '-lwayland-client', '-ldl', '-lm', '-o', str(vkgame)])
    built.append(vkgame)

    from build_c_v40 import build_v40
    built.extend(build_v40(_run, _symlink))

    for elf in built:
        _check_no_rwx(elf)
    print(f'[fermi_stack] Built {len(built)} targets (100% Pure FASM2 driver stack + C drop-in test harnesses, 0 RWX) -> {DIST}')
    return built


if __name__ == '__main__':
    build_all()

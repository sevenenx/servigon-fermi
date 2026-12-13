"""Unified Native C Stack Builder for Fermi-Servigon v1.0 (-Werror, 0 RWX)."""
import sys
sys.dont_write_bytecode = True

import json
import subprocess
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
CSRC = DRV_ROOT / 'csrc'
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

    # 1. Core libfermi.so (+ custom 3D + display IPC + SPIR-V/GLSL->sm_21 shader compiler v3)
    libfermi = DIST / 'libfermi.so'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS,
          str(CSRC / 'libfermi_ipc.c'), str(CSRC / 'libfermi_vram.c'),
          str(CSRC / 'libfermi_3d.c'), str(CSRC / 'libfermi_3d_ext.c'),
          str(CSRC / 'libfermi_tex_adv.c'), str(CSRC / 'libfermi_3d_adv.c'),
          str(CSRC / 'libfermi_disp.c'), str(CSRC / 'libfermi_gtt.c'),
          str(CSRC / 'libfermi_prime.c'),
          str(CSRC / 'fermi_glsl_lex.c'), str(CSRC / 'fermi_glsl_builtin.c'),
          str(CSRC / 'fermi_glsl_expr.c'), str(CSRC / 'fermi_glsl_stmt.c'),
          str(CSRC / 'fermi_glsl_cfg.c'),
          str(CSRC / 'fermi_glsl_v5_math.c'), str(CSRC / 'fermi_glsl_v5_lang.c'),
          str(CSRC / 'fermi_glsl_v5_stages.c'),
          str(CSRC / 'vk_spirv_sm21.c'), str(CSRC / 'vk_spirv_gfx.c'),
          *LDFLAGS_NOEXEC, '-o', str(libfermi)])
    built.append(libfermi)

    libcuda = DROPIN / 'libcuda.so.1'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS,
          str(CSRC / 'libcuda_fermi.c'), str(CSRC / 'libcuda_ext.c'),
          '-Wl,-soname,libcuda.so.1', f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}',
          *LDFLAGS_NOEXEC, '-lfermi', '-o', str(libcuda)])
    _symlink(DROPIN / 'libcuda.so', 'libcuda.so.1')
    _symlink(DIST / 'libcuda_fermi.so', 'dropin/libcuda.so.1')
    built.append(libcuda)

    # 2. Khronos Vulkan 1.1+ WSI ICD + manifest + OpenGL ES 2.0 / EGL 1.4
    libvk = DIST / 'libvulkan_fermi.so'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS,
          str(CSRC / 'vk_fermi_core.c'), str(CSRC / 'vk_fermi_mem.c'),
          str(CSRC / 'vk_fermi_game.c'), str(CSRC / 'vk_fermi_dxvk.c'),
          str(CSRC / 'vk_fermi_cmd.c'), str(CSRC / 'vk_fermi_wsi.c'),
          f'-L{DIST}', f'-Wl,-rpath,{DIST}', *LDFLAGS_NOEXEC,
          '-lfermi', '-lwayland-client', '-lX11', '-lXext', '-o', str(libvk)])
    built.append(libvk)

    (DIST / 'fermi_icd.json').write_text(json.dumps({
        'file_format_version': '1.0.0',
        'ICD': {'library_path': str(libvk.resolve()), 'api_version': '1.1.0'},
    }, indent=2) + '\n')

    libegl = DROPIN / 'libEGL.so.1'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS, str(CSRC / 'libegl_fermi.c'), str(CSRC / 'libegl_gbm_ext.c'),
          '-Wl,-soname,libEGL.so.1', f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}',
          *LDFLAGS_NOEXEC, '-lfermi', '-lX11', '-lXext', '-lwayland-client', '-ldl', '-o', str(libegl)])
    _symlink(DROPIN / 'libEGL.so', 'libEGL.so.1')
    _symlink(DIST / 'libEGL_fermi.so', 'dropin/libEGL.so.1')
    built.append(libegl)

    libgl = DROPIN / 'libGLESv2.so.2'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS,
          str(CSRC / 'libgles2_fermi.c'), str(CSRC / 'libgles2_prog.c'), str(CSRC / 'libgles2_draw.c'),
          '-Wl,-soname,libGLESv2.so.2', f'-L{DIST}', f'-L{DROPIN}', f'-Wl,-rpath,{DIST}:{DROPIN}',
          *LDFLAGS_NOEXEC, '-lfermi', '-lEGL', '-lm', '-o', str(libgl)])
    _symlink(DROPIN / 'libGLESv2.so', 'libGLESv2.so.2')
    _symlink(DIST / 'libGLESv2_fermi.so', 'dropin/libGLESv2.so.2')
    built.append(libgl)

    libgl_desk = DROPIN / 'libGL.so.1'
    _run(['gcc', '-fPIC', '-shared', *CFLAGS,
          str(CSRC / 'libglx_fermi.c'), str(CSRC / 'libgl_ffp.c'), str(CSRC / 'libgl_imm.c'),
          str(CSRC / 'libgl_core33.c'), str(CSRC / 'libgl_prog33.c'), str(CSRC / 'libgl_fbo33.c'),
          str(CSRC / 'libgl_core45.c'),
          '-Wl,-soname,libGL.so.1', f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}',
          *LDFLAGS_NOEXEC, '-lfermi', '-lX11', '-lXext', '-ldl', '-lm', '-o', str(libgl_desk)])
    _symlink(DROPIN / 'libGL.so', 'libGL.so.1')
    built.append(libgl_desk)

    # 3. Native C benchmarks & API verification binaries
    for name, src, libs in [
        ('fermi-smi', 'fermi_smi.c', ['-lfermi']),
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
    _run(['gcc', *CFLAGS, str(CSRC / 'fermi_display.c'), str(CSRC / 'fermi_disp_dcb.c'),
          str(CSRC / 'fermi_disp_aux.c'), str(CSRC / 'fermi_disp_dp.c'), str(CSRC / 'fermi_disp_evo.c'),
          f'-L{DIST}', f'-Wl,-rpath,{DIST}', *LDFLAGS_NOEXEC, '-lfermi', '-o', str(fdisp)])
    built.append(fdisp)

    # 4. Real-Time Wayland wl_shm + X11 XShm 3D Presenter (fermi-viewer)
    gen = Path('/tmp/fermi_wl_gen')
    gen.mkdir(parents=True, exist_ok=True)
    xdg_h, xdg_c, xdg_o = gen / 'xdg-shell-client-protocol.h', gen / 'xdg-shell-client-protocol.c', gen / 'xdg-shell-client-protocol.o'
    _run(['wayland-scanner', 'client-header', XDG_XML, str(xdg_h)])
    _run(['wayland-scanner', 'private-code', XDG_XML, str(xdg_c)])
    _run(['gcc', '-O2', '-c', str(xdg_c), '-o', str(xdg_o)])

    viewer = DIST / 'fermi-viewer'
    _run(['gcc', *CFLAGS, f'-I{gen}',
          str(CSRC / 'fermi_viewer.c'), str(CSRC / 'fermi_viewer_wl.c'),
          str(CSRC / 'fermi_viewer_x11.c'), str(xdg_o),
          f'-L{DIST}', f'-Wl,-rpath,{DIST}', *LDFLAGS_NOEXEC,
          '-lfermi', '-lwayland-client', '-lX11', '-lXext', '-lm', '-o', str(viewer)])
    built.append(viewer)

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
    print(f'[fermi_c_stack] Built {len(built)} native C libraries/binaries (-Werror, 0 RWX) -> {DIST}')
    return built


if __name__ == '__main__':
    build_all()

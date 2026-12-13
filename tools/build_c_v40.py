"""Modular v4.0 Native C Stack Builder Extension (libgbm, KMS, VA-API, VDPAU, AAA tests)."""
import sys
sys.dont_write_bytecode = True

from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
DROPIN = DIST / 'dropin'
CSRC = DRV_ROOT / 'csrc'
INC = DRV_ROOT / 'include'
CFLAGS = ['-O2', '-Wall', '-Wextra', '-Werror', f'-I{INC}', f'-I{CSRC}', '-I/usr/include/libdrm', f'-DFERMI_DEFAULT_DIST_DIR="{DIST}"']
LDFLAGS_NOEXEC = ['-Wl,-z,noexecstack']


def build_v40(run_fn, symlink_fn) -> list[Path]:
    built: list[Path] = []

    # K1: libdrm Atomic KMS + PRIME live verifier
    k1 = DIST / 'k1_kms_probe'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k1_kms_probe.c'), *LDFLAGS_NOEXEC, '-ldrm', '-o', str(k1)])
    built.append(k1)

    # K2: Drop-in libgbm.so.1 (40-bit GF108M PCIe GTT DMA-BUF <-> Linux 7.0 DRM GEM)
    libgbm = DROPIN / 'libgbm.so.1'
    run_fn(['gcc', '-fPIC', '-shared', *CFLAGS, str(CSRC / 'libgbm_fermi.c'),
            '-Wl,-soname,libgbm.so.1', f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}',
            *LDFLAGS_NOEXEC, '-lfermi', '-ldrm', '-o', str(libgbm)])
    symlink_fn(DROPIN / 'libgbm.so', 'libgbm.so.1')
    built.append(libgbm)

    # K2: Unmodified -ldrm -lgbm -lEGL -lGLESv2 kmscube-style zero-copy test (0 libfermi!)
    k2 = DIST / 'k2_gbm_kmscube'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k2_gbm_kmscube.c'), *LDFLAGS_NOEXEC,
            '-ldrm', '-lgbm', '-lEGL', '-lGLESv2', '-lm', '-o', str(k2)])
    built.append(k2)

    # K3: Shader Compiler v5 10-Shader Conformance Battery
    k3 = DIST / 'k3_shader_v5_test'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k3_shader_v5_test.c'),
            f'-L{DIST}', f'-Wl,-rpath,{DIST}', *LDFLAGS_NOEXEC, '-lfermi', '-lm', '-o', str(k3)])
    built.append(k3)

    # K4: Unmodified OpenGL 4.5 HDR/Compute/BC5/ACES + WebGL 2 / GLES 3.0 Probes (0 libfermi!)
    k4 = DIST / 'k4_gl45_hdr_demo'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k4_gl45_hdr_demo.c'), *LDFLAGS_NOEXEC, '-lGL', '-lX11', '-lm', '-o', str(k4)])
    built.append(k4)
    k4es = DIST / 'k4_gles3_probe'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k4_gles3_probe.c'), *LDFLAGS_NOEXEC, '-lEGL', '-lGLESv2', '-o', str(k4es)])
    built.append(k4es)

    # K5: Unmodified DXVK-grade Vulkan 1.1+ Multi-Pass Harness (0 libfermi!)
    gen = Path('/tmp/fermi_wl_gen')
    k5 = DIST / 'k5_vk_dxvk_harness'
    run_fn(['gcc', *CFLAGS, f'-I{gen}', str(CSRC / 'k5_vk_dxvk_harness.c'),
            str(gen / 'xdg-shell-client-protocol.o'), *LDFLAGS_NOEXEC,
            '-lwayland-client', '-ldl', '-lm', '-o', str(k5)])
    built.append(k5)

    # K6: 100% Open Blob-Free VA-API (fermi_drv_video.so) & VDPAU (libvdpau_fermi.so.1)
    va_drv = DROPIN / 'fermi_drv_video.so'
    run_fn(['gcc', '-fPIC', '-shared', *CFLAGS,
            str(CSRC / 'libva_fermi_drv.c'), str(CSRC / 'libva_fermi_ops.c'),
            f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}', *LDFLAGS_NOEXEC,
            '-lfermi', '-lm', '-o', str(va_drv)])
    built.append(va_drv)
    vdp_drv = DROPIN / 'libvdpau_fermi.so.1'
    run_fn(['gcc', '-fPIC', '-shared', *CFLAGS, str(CSRC / 'libvdpau_fermi.c'),
            '-Wl,-soname,libvdpau_fermi.so.1', f'-L{DIST}', f'-Wl,-rpath,{DIST}:{DROPIN}',
            *LDFLAGS_NOEXEC, '-lfermi', '-lX11', '-o', str(vdp_drv)])
    symlink_fn(DROPIN / 'libvdpau_fermi.so', 'libvdpau_fermi.so.1')
    built.append(vdp_drv)
    k6 = DIST / 'k6_video_bench'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k6_video_bench.c'), *LDFLAGS_NOEXEC,
            '-lX11', '-ldl', '-lm', '-o', str(k6)])
    built.append(k6)

    # K7: Live ffmpeg -> VA-API -> dma-buf -> EGLImage -> 3D Video-as-Texture (0 libfermi!)
    k7 = DIST / 'k7_video_tex3d'
    run_fn(['gcc', *CFLAGS, str(CSRC / 'k7_video_tex3d.c'), *LDFLAGS_NOEXEC,
            '-lEGL', '-lGLESv2', '-ldl', '-o', str(k7)])
    built.append(k7)

    return built

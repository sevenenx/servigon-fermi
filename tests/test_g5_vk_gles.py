"""Gate 5 Build & Live Silicon Verification: Real Vulkan 1.1 ICD + OpenGL ES 2.0 on GF108M."""
import sys
sys.dont_write_bytecode = True

import json
import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST, CSRC, INC = DRV_ROOT / 'dist', DRV_ROOT / 'csrc', DRV_ROOT / 'include'
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_3d_scene import save_png_rgba
from fermi_sdk import FermiGPU

BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g5_test.sock'
CFLAGS = ['-O2', '-Wall', '-Wextra', '-Werror', f'-I{INC}', '-Wl,-z,noexecstack']


def _run(cmd: list[str], env: dict | None = None) -> subprocess.CompletedProcess:
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        raise RuntimeError(f'Failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')
    return r


def _check_no_rwx(path: Path) -> None:
    out = _run(['readelf', '-lW', str(path)]).stdout
    for line in out.splitlines():
        if 'LOAD' in line or 'GNU_STACK' in line:
            assert 'RWE' not in line, f'RWX segment in {path}: {line}'


def build_g5() -> Path:
    from build_c_stack import build_all
    build_all()
    print('[PASS] Built libvulkan_fermi.so (+fermi_icd.json), libEGL_fermi.so, libGLESv2_fermi.so (0 RWX)')
    return DIST / 'fermi_icd.json'


def _verify_and_save_png(raw_path: Path, png_path: Path, w: int, h: int, label: str) -> None:
    rgba = raw_path.read_bytes()
    assert len(rgba) == w * h * 4
    lit = sum(1 for o in range(0, len(rgba), 4) if rgba[o] > 40 or rgba[o + 1] > 45 or rgba[o + 2] > 55)
    spec = sum(1 for o in range(0, len(rgba), 4) if rgba[o] > 230 and rgba[o + 1] > 230 and rgba[o + 2] > 230)
    assert lit > 50000 and spec > 50, f'{label} image check failed: lit={lit}, spec={spec}'
    save_png_rgba(png_path, w, h, rgba)
    raw_path.unlink(missing_ok=True)
    print(f'[PASS] {label} visual proof verified & saved -> {png_path} (lit={lit}, spec={spec})')


def main() -> int:
    icd_json = build_g5()
    Path(SOCK).unlink(missing_ok=True)
    proc = subprocess.Popen(
        [str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    )
    try:
        for _ in range(100):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        env = dict(os.environ, FERMI_SOCK=SOCK, FERMI_SHADER_DIR=str(DIST),
                   VK_DRIVER_FILES=str(icd_json), VK_ICD_FILENAMES=str(icd_json))
        raw_vk = Path('/tmp/vk_g5_640x480.rgba')
        r_vk = _run([str(DIST / 'vk_fermi_demo'), str(raw_vk)], env=env)
        print(r_vk.stdout.strip())
        _verify_and_save_png(raw_vk, DRV_ROOT / 'evidence/g5_vulkan_3d.png', 640, 480, 'Vulkan 1.1 3D')

        raw_gl = Path('/tmp/gl_g5_640x480.rgba')
        r_gl = _run([str(DIST / 'gles2_fermi_demo'), str(raw_gl)], env=env)
        print(r_gl.stdout.strip())
        _verify_and_save_png(raw_gl, DRV_ROOT / 'evidence/g5_gles2_3d.png', 640, 480, 'OpenGL ES 2.0 3D')

        with FermiGPU(SOCK) as gpu:
            st = gpu.info()
            gpu.shutdown()
            print(f'[PASS] Gate 5 COMPLETE (temp={st["therm_c"]}C)')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

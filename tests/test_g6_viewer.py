"""Gate 6 Live Verification: Real-Time 1280x720 3D Viewer (Wayland wl_shm + X11 XShm)."""
import sys
sys.dont_write_bytecode = True

import os
import re
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
CSRC = DRV_ROOT / 'csrc'
INC = DRV_ROOT / 'include'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_g6_test.sock'
XDG_XML = '/usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml'

sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_sdk import FermiGPU


def _run(cmd: list[str], env: dict | None = None) -> subprocess.CompletedProcess:
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        raise RuntimeError(f'Failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')
    return r


def _check_no_rwx(elf: Path) -> None:
    r = _run(['readelf', '-lW', str(elf)])
    assert ' RWE ' not in r.stdout, f'RWX segment detected in {elf}!'


def build_viewer() -> Path:
    gen = Path('/tmp/fermi_wl_gen')
    gen.mkdir(parents=True, exist_ok=True)
    xdg_h = gen / 'xdg-shell-client-protocol.h'
    xdg_c = gen / 'xdg-shell-client-protocol.c'
    xdg_o = gen / 'xdg-shell-client-protocol.o'
    _run(['wayland-scanner', 'client-header', XDG_XML, str(xdg_h)])
    _run(['wayland-scanner', 'private-code', XDG_XML, str(xdg_c)])
    _run(['gcc', '-O2', '-c', str(xdg_c), '-o', str(xdg_o)])

    viewer = DIST / 'fermi-viewer'
    _run([
        'gcc', '-O2', '-Wall', '-Wextra', '-Werror', f'-I{INC}', f'-I{CSRC}', f'-I{gen}',
        str(CSRC / 'fermi_viewer.c'), str(CSRC / 'fermi_viewer_wl.c'),
        str(CSRC / 'fermi_viewer_x11.c'), str(xdg_o),
        f'-L{DIST}', f'-Wl,-rpath,{DIST}', '-Wl,-z,noexecstack',
        '-lfermi', '-lwayland-client', '-lX11', '-lXext', '-lm', '-o', str(viewer),
    ])
    _check_no_rwx(viewer)
    print(f'[PASS] Built {viewer.name} (Wayland wl_shm + X11 XShm, -Werror, 0 RWX)')
    return viewer


def main() -> int:
    viewer = build_viewer()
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
        env = dict(os.environ, FERMI_SOCK=SOCK, FERMI_SHADER_DIR=str(DIST))

        # 1. Headless 1280x720 60-frame live GPU render + M2MF detile benchmark (>= 60 FPS!)
        r_hd = _run([str(viewer), '--width', '1280', '--height', '720', '--headless-frames', '60'], env=env)
        print(r_hd.stdout.strip())
        m = re.search(r'(\d+\.\d+) FPS wall \((\d+\.\d+) FPS GPU\+Detile\)', r_hd.stdout)
        assert m, f'Missing FPS output: {r_hd.stdout}'
        wall_fps, gpu_fps = float(m.group(1)), float(m.group(2))
        assert wall_fps >= 60.0 and gpu_fps >= 60.0, f'720p FPS below 60: wall={wall_fps}, gpu={gpu_fps}'

        # 2. Real Live Wayland wl_shm window (30 frames @ 1280x720) + X11 XShm fallback (10 frames)
        if os.environ.get('WAYLAND_DISPLAY') or os.environ.get('DISPLAY'):
            r_wl = _run([str(viewer), '--width', '1280', '--height', '720',
                         '--window-frames', '30', '--backend', 'wayland'], env=env)
            print(r_wl.stdout.strip())
            assert 'backend=wayland-wl_shm' in r_wl.stdout
            if os.environ.get('DISPLAY'):
                r_x = _run([str(viewer), '--width', '1280', '--height', '720',
                            '--window-frames', '10', '--backend', 'x11'], env=env)
                print(r_x.stdout.strip())
                assert 'backend=x11-xshm' in r_x.stdout

        with FermiGPU(SOCK) as gpu:
            gpu.boost(False)
            st = gpu.info()
            gpu.shutdown()
            print(f'[PASS] Gate 6 COMPLETE (720p wall={wall_fps:.1f} FPS, GPU={gpu_fps:.1f} FPS, temp={st["therm_c"]}C)')
    finally:
        if proc.poll() is None:
            proc.terminate()
        proc.wait(timeout=5)
        Path(SOCK).unlink(missing_ok=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

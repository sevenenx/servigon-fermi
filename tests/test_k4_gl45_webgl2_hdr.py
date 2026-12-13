#!/usr/bin/env python3
"""Gate K4 Live Test: OpenGL 4.5 Core HDR PBR + Compute + BC5 + ACES + WebGL 2/GLES 3.0 on GF108M."""
import os
import re
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist'
BAR0 = '/sys/bus/pci/devices/0000:01:00.0/resource0'
BAR1 = '/sys/bus/pci/devices/0000:01:00.0/resource1_wc'
SOCK = '/tmp/fermi_k4_test.sock'
RAW = Path('/tmp/fermi_k4_hdr.rgba')


def main() -> None:
    Path(SOCK).unlink(missing_ok=True)
    RAW.unlink(missing_ok=True)
    for bname, need in (('k4_gl45_hdr_demo', 'libGL.so.1'), ('k4_gles3_probe', 'libGLESv2.so.2')):
        ldd = subprocess.run(['readelf', '-d', str(DIST / bname)], capture_output=True, text=True).stdout
        assert 'libfermi' not in ldd and need in ldd, f'{bname} must be pure standard {need}!'

    daemon = subprocess.Popen([str(DIST / 'fermi-daemon'), BAR0, BAR1, SOCK, '--live'],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        for _ in range(80):
            if Path(SOCK).exists():
                break
            time.sleep(0.05)
        assert Path(SOCK).exists(), 'fermi-daemon failed to start'
        env = os.environ.copy()
        env['FERMI_SOCK'] = SOCK
        env['FERMI_SHADER_DIR'] = str(DIST)
        env['LD_LIBRARY_PATH'] = f"{DIST / 'dropin'}:{DIST}"

        r1 = subprocess.run([str(DIST / 'k4_gl45_hdr_demo'), str(RAW)], env=env, capture_output=True, text=True, timeout=20)
        print(r1.stdout.strip())
        if r1.stderr:
            print(r1.stderr.strip())
        assert r1.returncode == 0 and 'K4_GL45_OK' in r1.stdout, f'k4_gl45_hdr_demo failed ({r1.returncode})'
        fps = float(re.search(r'fps=([0-9.]+)', r1.stdout).group(1))
        gns = int(re.search(r'gpu_ns=(\d+)', r1.stdout).group(1))
        py = float(re.search(r'part_y=([0-9.\-]+)', r1.stdout).group(1))
        assert fps >= 90.0, f'FPS {fps:.1f} < 90'
        assert gns > 0 and abs(py - 10.19375) < 0.05 and 'err=0' in r1.stdout, f'bad K4 metrics: {r1.stdout}'
        assert RAW.exists() and RAW.stat().st_size == 512 * 512 * 4
        data = RAW.read_bytes()
        uniq = len(set(data[i:i + 3] for i in range(0, len(data), 64)))
        assert uniq > 100, f'too few PBR colors ({uniq})'
        RAW.unlink(missing_ok=True)

        r2 = subprocess.run([str(DIST / 'k4_gles3_probe')], env=env, capture_output=True, text=True, timeout=15)
        print(r2.stdout.strip())
        if r2.stderr:
            print(r2.stderr.strip())
        assert r2.returncode == 0 and 'K4_GLES3_OK' in r2.stdout and 'OpenGL ES 3.0' in r2.stdout, 'GLES3 probe failed'
        print(f'[PASS] Gate K4 COMPLETE (OpenGL 4.5 HDR PBR {fps:.1f} FPS, gpu_ns={gns}, uniq={uniq}, WebGL2/GLES3 OK)')
    finally:
        subprocess.run([str(DIST / 'fermi-client'), SOCK, '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=3)
        try:
            daemon.wait(timeout=3)
        except subprocess.TimeoutExpired:
            daemon.kill()
        Path(SOCK).unlink(missing_ok=True)


if __name__ == '__main__':
    main()

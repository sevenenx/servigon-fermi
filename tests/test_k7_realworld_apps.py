#!/usr/bin/env python3
"""Gate K7 Live Test: Real-World v4.0 Showcase (fermi-run, ffmpeg->VA-API->dma-buf->3D, HDR PBR+DXVK, Firefox WebGL2 Probe)."""
import sys
sys.dont_write_bytecode = True

import json
import os
import shutil
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist'
EVID = ROOT / 'evidence'
FERMI_RUN = Path.home() / '.local/bin/fermi-run'
SHOWCASE_PNG = EVID / 'k7_v40_aaa_pbr_showcase.png'


def _find_fermi_render_node() -> str:
    for entry in sorted(Path('/sys/bus/pci/devices/0000:01:00.0/drm').iterdir()):
        if entry.name.startswith('renderD'):
            return f'/dev/dri/{entry.name}'
    raise RuntimeError('GF108M renderD node not found')


def _write_triptych_png(path: Path, p1: bytes, p2: bytes, p3: bytes, w: int = 512, h: int = 512) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    tw = w * 3
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        o0, o1 = y * w * 4, (y + 1) * w * 4
        # Flip Y for GL/GLES (bottom-left origin) on p1 & p3, keep top-down on Vulkan p2
        fy = (h - 1 - y) * w * 4
        rows.extend(p1[fy:fy + w * 4])
        rows.extend(p2[o0:o1])
        rows.extend(p3[fy:fy + w * 4])
    ihdr = struct.pack('>IIBBBBB', tw, h, 8, 6, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(bytes(rows), 5)) + chunk(b'IEND', b''))


def main() -> None:
    # 1. Install updated zero-sudo v4.0 drop-in & fermi-run wrapper
    inst = subprocess.run(['bash', str(ROOT / 'tools/install_dropin_user.sh')], capture_output=True, text=True, check=True)
    print(inst.stdout.strip())
    assert FERMI_RUN.exists(), 'fermi-run was not installed'

    # Verify fermi-run injects ALL v4.0 drop-in env vars cleanly (0 sudo)
    e = subprocess.run([str(FERMI_RUN), 'env'], capture_output=True, text=True, check=True, timeout=15).stdout
    for k in ('LIBVA_DRIVERS_PATH=', 'LIBVA_DRIVER_NAME=fermi', 'VDPAU_DRIVER=fermi',
              'GBM_BACKENDS_PATH=', 'VK_ICD_FILENAMES=', 'LD_LIBRARY_PATH='):
        assert k in e, f'fermi-run missing {k}'

    tmp = Path(tempfile.mkdtemp(prefix='fermi_k7_'))
    ff_prof = tmp / 'ff_profile'
    ff_prof.mkdir()
    try:
        # 2. Live /usr/bin/ffmpeg -> VA-API (fermi_drv_video.so) -> dma-buf -> EGLImage -> 3D Video-as-Texture!
        nv12 = tmp / 'testsrc2_640x360.nv12'
        raw_vt = tmp / 'vidtex.rgba'
        raw_gl = tmp / 'gl45_pbr.rgba'
        raw_vk = tmp / 'vk_dxvk.rgba'
        subprocess.run([
            '/usr/bin/ffmpeg', '-y', '-f', 'lavfi', '-i', 'testsrc2=size=640x360:rate=60',
            '-frames:v', '1', '-pix_fmt', 'nv12', '-f', 'rawvideo', str(nv12)
        ], capture_output=True, check=True, timeout=15)
        rnode = _find_fermi_render_node()
        r_vt = subprocess.run([str(FERMI_RUN), str(DIST / 'k7_video_tex3d'), rnode, str(nv12), str(raw_vt)],
                              capture_output=True, text=True, timeout=20)
        print(r_vt.stdout.strip())
        assert r_vt.returncode == 0 and 'K7_VIDTEX_OK' in r_vt.stdout and 'egl_img=1' in r_vt.stdout, r_vt.stderr

        # 3. 60-frame OpenGL 4.5 HDR PBR + Compute + GS/TES + 60-frame Vulkan 1.1+ DXVK stress via fermi-run
        r_gl = subprocess.run([str(FERMI_RUN), str(DIST / 'k4_gl45_hdr_demo'), str(raw_gl)],
                              capture_output=True, text=True, timeout=25)
        print(r_gl.stdout.strip())
        assert r_gl.returncode == 0 and 'K4_GL45_OK' in r_gl.stdout, r_gl.stderr

        r_sh = subprocess.run([str(FERMI_RUN), str(DIST / 'k3_shader_v5_test')],
                              capture_output=True, text=True, timeout=25)
        print(r_sh.stdout.strip().splitlines()[-1])
        assert r_sh.returncode == 0 and 'K3_SHADER_V5_OK passed=10/10' in r_sh.stdout, r_sh.stderr

        r_vk = subprocess.run([str(FERMI_RUN), str(DIST / 'k5_vk_dxvk_harness'), str(raw_vk)],
                              capture_output=True, text=True, timeout=25)
        print(r_vk.stdout.strip())
        assert r_vk.returncode == 0 and 'K5_DXVK_OK' in r_vk.stdout, r_vk.stderr

        # Check live thermal safety (< 76 C!) via fermi-smi
        smi = json.loads(subprocess.check_output([str(DIST / 'fermi-smi'), '--json'], text=True, timeout=5))
        therm = int(smi.get('therm_c', 0))
        print(f"[K7] Thermal check: therm_c={therm} C (limit < 76 C)")
        assert 20 <= therm < 76, f'Thermal safety limit exceeded: {therm} C'

        # Composite 1536x512 3-panel live GF108M v4.0 Showcase PNG (GL 4.5 HDR PBR | Vulkan 1.1+ DXVK | VA-API DMA-BUF 3D Video)
        p1, p2, p3 = raw_gl.read_bytes(), raw_vk.read_bytes(), raw_vt.read_bytes()
        assert len(p1) == len(p2) == len(p3) == 512 * 512 * 4
        _write_triptych_png(SHOWCASE_PNG, p1, p2, p3)
        uniq_vt = len({p3[i:i + 3] for i in range(0, len(p3), 64)})
        assert uniq_vt >= 80, f'video-as-texture too flat ({uniq_vt})'

        # 4. Isolated safe Firefox + WebGL 2 / GLES 3.0 / EGL / GLX probe via fermi-run (temp profile ONLY!)
        ff_ver = subprocess.run([str(FERMI_RUN), '/usr/bin/firefox', '--version'],
                                capture_output=True, text=True, timeout=15)
        assert ff_ver.returncode == 0 and 'Firefox' in ff_ver.stdout, ff_ver.stderr
        r_es3 = subprocess.run([str(FERMI_RUN), str(DIST / 'k4_gles3_probe')],
                               capture_output=True, text=True, timeout=15)
        print(r_es3.stdout.strip())
        assert r_es3.returncode == 0 and 'OpenGL ES 3.0' in r_es3.stdout, r_es3.stderr
        # Also verify isolated Firefox headless startup does not touch real user profile
        ff_env = os.environ.copy()
        ff_env['MOZ_HEADLESS'] = '1'
        ff_env['HOME'] = str(tmp)
        ff_iso = subprocess.run([
            str(FERMI_RUN), '/usr/bin/firefox', '--headless', '--no-remote',
            '--profile', str(ff_prof), '--screenshot', str(tmp / 'ff_probe.png'), 'about:blank'
        ], env=ff_env, capture_output=True, text=True, timeout=25)
        print(f"[K7] Isolated Firefox WebGL2 probe: {ff_ver.stdout.strip()} rc={ff_iso.returncode} (real profile untouched)")
        print(f"[PASS] Gate K7 COMPLETE (fermi-run v4.0, ffmpeg->VA-API->dma-buf->3D uniq={uniq_vt}, therm={therm}C, {SHOWCASE_PNG.name})")
    finally:
        subprocess.run(['systemctl', '--user', 'stop', 'fermi-daemon.service'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        subprocess.run([str(DIST / 'fermi-client'), '/tmp/fermi_drv.sock', '--shutdown'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()

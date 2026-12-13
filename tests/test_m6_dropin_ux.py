"""Grind M6 Live Test: Zero-Sudo install_dropin_user.sh, fermi-run, fermi-smi, libcuda.so.1 & i915 isolation."""
import sys
sys.dont_write_bytecode = True

import ctypes
import json
import os
import subprocess
import time
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
DROPIN = DIST / 'dropin'
INSTALLER = DRV_ROOT / 'tools/install_dropin_user.sh'
BIN_DIR = Path.home() / '.local/bin'


def _run(cmd: list[str], env: dict | None = None, timeout: int = 30) -> subprocess.CompletedProcess:
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=timeout)
    if r.returncode != 0:
        raise RuntimeError(f'Command failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')
    return r


def _test_cuda_streams_and_ctx_stack() -> None:
    lib = ctypes.CDLL(str(DROPIN / 'libcuda.so.1'))
    assert lib.cuInit(0) == 0
    ctx1 = ctypes.c_void_p()
    ctx2 = ctypes.c_void_p()
    cur = ctypes.c_void_p()
    st = ctypes.c_void_p()
    assert lib.cuCtxCreate(ctypes.byref(ctx1), 0, 0) == 0
    assert lib.cuCtxCreate(ctypes.byref(ctx2), 0, 0) == 0
    assert lib.cuCtxPushCurrent(ctx1) == 0
    assert lib.cuCtxGetCurrent(ctypes.byref(cur)) == 0 and cur.value == ctx1.value
    assert lib.cuStreamCreate(ctypes.byref(st), 0) == 0 and st.value
    assert lib.cuStreamSynchronize(st) == 0
    assert lib.cuStreamDestroy(st) == 0
    popped = ctypes.c_void_p()
    assert lib.cuCtxPopCurrent(ctypes.byref(popped)) == 0 and popped.value == ctx1.value
    assert lib.cuCtxGetCurrent(ctypes.byref(cur)) == 0 and cur.value == ctx2.value
    assert lib.cuCtxDestroy(ctx2) == 0
    assert lib.cuCtxDestroy(ctx1) == 0
    print('[PASS] libcuda.so.1 cuStreamCreate/Sync/Destroy + cuCtxPush/Pop/GetCurrent verified live!')


def main() -> int:
    # 1. Verify zero-sudo installation
    os.chmod(INSTALLER, 0o755)
    inst = _run([str(INSTALLER)])
    print(inst.stdout.strip())
    for p in [BIN_DIR / 'fermi-run', BIN_DIR / 'fermi-smi', BIN_DIR / 'fermi-viewer',
              Path.home() / '.config/vulkan/icd.d/fermi_icd.json',
              Path.home() / '.config/systemd/user/fermi-daemon.service']:
        assert p.exists(), f'Missing installed file: {p}'

    # 2. Verify Intel i915 is 100% untouched AND default system apps do NOT load dropin libs without fermi-run
    i915 = _run(['lspci', '-k', '-s', '00:02.0']).stdout
    assert 'Kernel driver in use: i915' in i915, i915
    sys_ldd = _run(['ldd', str(DIST / 'glxgears_std')]).stdout
    assert str(DROPIN) not in sys_ldd, f'System default polluted by dropin!\n{sys_ldd}'
    print('[PASS] Intel i915 untouched & default system loader clean without fermi-run')

    # 3. Start systemd --user daemon and run ALL 4 drop-in API stacks via `fermi-run`!
    fermi_run = str(BIN_DIR / 'fermi-run')
    fermi_smi = str(BIN_DIR / 'fermi-smi')
    try:
        _run(['systemctl', '--user', 'restart', 'fermi-daemon.service'])
        ready = False
        for _ in range(80):
            if subprocess.run([fermi_smi, '--json'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0:
                ready = True
                break
            time.sleep(0.05)
        assert ready, 'fermi-daemon.service never answered fermi-smi'

        smi_txt = _run([fermi_smi]).stdout
        smi_js = json.loads(_run([fermi_smi, '--json']).stdout)
        assert 'GF108M' in smi_txt and smi_js['vram_total_bytes'] == 480 * 1024 * 1024
        print(f'[PASS] fermi-smi live via systemd --user: {smi_js["mhz"]} MHz, {smi_js["therm_c"]}C, {smi_js["pm"]}')

        # CUDA streams/ctx stack on live systemd daemon
        _test_cuda_streams_and_ctx_stack()

        # Run all 4 standard stacks through `fermi-run`!
        r_vk = _run([fermi_run, str(DIST / 'vkcube_wsi'), '/tmp/m6_vk.rgba', '8'])
        assert 'VK_WSI_OK frames=8' in r_vk.stdout, r_vk.stdout
        print(f'[PASS] fermi-run Vulkan WSI: {r_vk.stdout.strip().splitlines()[-1]}')

        r_es2 = _run([fermi_run, str(DIST / 'es2gears_dropin'), '/tmp/m6_es2.rgba', '8'])
        assert 'ES2_DROPIN_OK frames=8' in r_es2.stdout, r_es2.stdout
        print(f'[PASS] fermi-run OpenGL ES 2.0: {r_es2.stdout.strip().splitlines()[-1]}')

        r_glx = _run([fermi_run, str(DIST / 'glxgears_std'), '/tmp/m6_glx.rgba', '24'])
        assert 'GLXGEARS_OK frames=24' in r_glx.stdout, r_glx.stdout
        print(f'[PASS] fermi-run Desktop GL/GLX glxgears: {r_glx.stdout.strip().splitlines()[-1]}')

        r_cu = _run([fermi_run, str(DIST / 'c_cuda_demo'), str(DIST / 'sgemm128x128_sm21.bin')])
        assert 'GFLOPS' in r_cu.stdout, r_cu.stdout
        print(f'[PASS] fermi-run CUDA Driver API: {r_cu.stdout.strip().splitlines()[-1]}')

        for tmp in ('/tmp/m6_vk.rgba', '/tmp/m6_es2.rgba', '/tmp/m6_glx.rgba'):
            Path(tmp).unlink(missing_ok=True)
        print('[M6] ALL ZERO-SUDO DROP-IN UX CHECKS PASSED LIVE ON GF108M SILICON!')
        return 0
    finally:
        subprocess.run(['systemctl', '--user', 'stop', 'fermi-daemon.service'],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        Path('/tmp/fermi_drv.sock').unlink(missing_ok=True)


if __name__ == '__main__':
    raise SystemExit(main())

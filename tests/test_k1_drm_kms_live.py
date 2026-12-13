#!/usr/bin/env python3
"""Gate K1 Live Test: Linux 7.0 Atomic DRM/KMS + GEM-SHMEM + PRIME Render Node (/dev/dri/card* + renderD*)."""
import sys
sys.dont_write_bytecode = True

import subprocess
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
HW = '/usr/local/libexec/fermi-hw'
PCI_DRM = Path('/sys/bus/pci/devices/0000:01:00.0/drm')
I915_DRV = Path('/sys/bus/pci/devices/0000:00:02.0/driver')


def find_gf108_dri() -> tuple[str, str]:
    cards = sorted(p.name for p in PCI_DRM.glob('card*'))
    renders = sorted(p.name for p in PCI_DRM.glob('renderD*'))
    assert cards and renders, f'Missing GF108M DRI nodes under {PCI_DRM}: cards={cards} renders={renders}'
    return f'/dev/dri/{cards[0]}', f'/dev/dri/{renders[0]}'


def main() -> int:
    # Ensure fermi_bridge v4.0 is loaded (re-run bridge-load)
    subprocess.run(['sudo', '-n', HW, 'bridge-load'], check=True)
    assert I915_DRV.resolve().name == 'i915', 'Intel i915 must remain untouched!'
    card, render = find_gf108_dri()
    assert card != '/dev/dri/card1', f'GF108M must not collide with i915 card1: {card}'
    assert render != '/dev/dri/renderD128', f'GF108M must not collide with i915 renderD128: {render}'

    probe = DIST / 'k1_kms_probe'
    subprocess.run(['gcc', '-O2', '-Wall', '-Wextra', '-Werror', '-Wl,-z,noexecstack',
                    '-I/usr/include/libdrm', str(DRV_ROOT / 'csrc' / 'k1_kms_probe.c'),
                    '-ldrm', '-o', str(probe)], check=True)
    out = subprocess.check_output([str(probe), card, render], text=True, timeout=15).strip()
    print('[K1 LIVE]', out)
    assert 'K1_KMS_OK' in out and 'drv=fermi_bridge v4.0' in out and 'prime_ok=1' in out, out

    # Verify zero kernel warnings/oops in dmesg
    dm = subprocess.check_output(['sudo', '-n', HW, 'dmesg'], text=True)
    for bad in ('BUG:', 'Oops:', 'WARNING:', 'Call Trace', 'storm guard'):
        assert bad not in dm, f'Kernel error in dmesg: {bad}'

    print(f'[K1 PASS] GF108M Linux 7.0 Atomic DRM/KMS live on {card} + {render} (i915 card1 untouched, clean dmesg)!')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

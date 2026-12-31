#!/usr/bin/env python3
"""Build 100% Pure FASM2 Ring-0 fermi_bridge.ko for Linux 7.x (0 .c in kmod/).

Pipeline:
  1. Extract live kernel struct sizes/offsets into kmod/kmod_offsets.inc.
  2. Assemble all kmod/fermi_bridge_*.asm -> ELF64 .o via fasm2_elf_obj.py.
  3. Link relocatable fermi_bridge_fasm2.o_shipped (100% pure FASM2 code).
  4. Hand off to Linux Kbuild (objtool + modpost + MODVERSIONS + module.lds)
     in an ephemeral /tmp dir to emit dist/fermi_bridge.ko (0 .c in repo!).
"""
import platform
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KMOD = ROOT / 'kmod'
DIST = ROOT / 'dist'
TOOLS = ROOT / 'tools'
sys.path.insert(0, str(TOOLS))
from fasm2_elf_obj import assemble_obj
from gen_kmod_offsets import generate as gen_offsets

OBJ_MODULES = [
    'vram', 'vram_init', 'pramin', 'pm', 'vram_alloc', 'pfifo', 'userptr',
    'fence', 'telem', 'fb', 'fb_dma', 'aux', 'i2c', 'probe', 'dp', 'sor', 'evo', 'evo_mode',
    'irq', 'irq_wait', 'dma', 'dma_ioc', 'mmap', 'dmabuf', 'conn', 'kms',
    'kms_init', 'ioctl', 'main',
]


def _run(cmd: list[str], cwd: Path | None = None) -> None:
    r = subprocess.run(cmd, cwd=str(cwd) if cwd else None, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'Command failed ({r.returncode}): {cmd}\n{r.stdout}\n{r.stderr}')
    for line in r.stderr.splitlines():
        if 'objtool:' in line or 'WARNING:' in line or 'ERROR:' in line:
            print(line, file=sys.stderr)


def build_kmod(kdir: Path, out_ko: Path) -> None:
    kcc = shutil.which('x86_64-linux-gnu-gcc-13') or shutil.which('gcc') or 'gcc'
    gen_offsets(kdir, KMOD / 'kmod_offsets.inc')
    with tempfile.TemporaryDirectory(prefix='fermi_kmod_fasm2_') as td:
        tdp = Path(td)
        objs: list[str] = []
        for mod in OBJ_MODULES:
            src = KMOD / f'fermi_bridge_{mod}.asm'
            obj = tdp / f'fermi_bridge_{mod}.o'
            assemble_obj(src, obj, [str(KMOD)])
            objs.append(str(obj))

        shipped = tdp / 'fermi_bridge_fasm2.obj'
        _run(['ld', '-m', 'elf_x86_64', '-z', 'noexecstack',
              '--no-warn-rwx-segments', '-r', '-o', str(shipped), *objs])

        (tdp / 'Makefile').write_text(
            'obj-m := fermi_bridge.o\n'
            'fermi_bridge-y := fermi_bridge_fasm2.o\n'
            '$(obj)/fermi_bridge_fasm2.o: $(src)/fermi_bridge_fasm2.obj FORCE\n'
            '\t@cp -f $< $@ && : > $(dir $@).$(notdir $@).cmd\n', encoding='utf-8')
        _run(['make', '-C', str(kdir), f'M={td}', f'CC={kcc}', 'modules'])

        built = tdp / 'fermi_bridge.ko'
        if not built.is_file():
            raise RuntimeError('Kbuild did not emit fermi_bridge.ko')
        out_ko.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(built, out_ko)
        shutil.copy2(built, KMOD / 'fermi_bridge.ko')
    print(f'[FASM2 RING-0] Built 100% pure FASM2 {out_ko} ({out_ko.stat().st_size} B, {len(OBJ_MODULES)} .asm modules)')


if __name__ == '__main__':
    kdir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(f'/lib/modules/{platform.release()}/build')
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else DIST / 'fermi_bridge.ko'
    build_kmod(kdir, out)

#!/usr/bin/env python3
"""Pure FASM2 ELF64 relocatable .o assembler + STT_FUNC/STT_OBJECT st_size stamper.

Shared by BOTH Ring-0 Linux 7.x kmod/*.asm (objtool-clean) AND Ring-3 .so/.elf
FASM2 modules (0 RWX, 0 AVX2, deterministic ELF64 builds).
"""
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

FASM2_DEFAULT = shutil.which('fasm2') or str(Path.home() / '.local/share/usb-text/fasm2/fasm2')
SHT_SYMTAB = 2
SHT_RELA = 4
STB_LOCAL, STB_GLOBAL = 0, 1
STT_OBJECT, STT_FUNC = 1, 2


def _read_cstr(blob: bytes, off: int) -> str:
    end = blob.find(b'\x00', off)
    return blob[off:end if end >= 0 else len(blob)].decode('utf-8', 'replace')


def stamp_elf64_obj(path: Path) -> None:
    """Stamp STT_FUNC/STT_OBJECT & st_size from __fend_*/__oend_* markers cleanly."""
    data = bytearray(path.read_bytes())
    e_shoff, = struct.unpack_from('<Q', data, 40)
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from('<HHH', data, 58)
    shdrs = [list(struct.unpack_from('<IIQQQQIIQQ', data, e_shoff + i * e_shentsize))
             for i in range(e_shnum)]
    sym_idx = next((i for i, h in enumerate(shdrs) if h[1] == SHT_SYMTAB), -1)
    if sym_idx < 0:
        return
    sym_h = shdrs[sym_idx]
    str_h = shdrs[sym_h[6]]
    strtab = bytes(data[str_h[4]:str_h[4] + str_h[5]])
    n_syms = sym_h[5] // 24
    syms = []
    for i in range(n_syms):
        st_name, st_info, st_other, st_shndx, st_val, st_size = struct.unpack_from(
            '<IBBHQQ', data, sym_h[4] + i * 24)
        syms.append([st_name, st_info, st_other, st_shndx, st_val, st_size,
                     _read_cstr(strtab, st_name), i])

    fend = {s[6][7:].lstrip('#'): (s[3], s[4]) for s in syms if s[6].startswith('__fend_')}
    oend = {s[6][7:].lstrip('#'): (s[3], s[4]) for s in syms if s[6].startswith('__oend_')}
    loc_set = {s[6][7:].lstrip('#') for s in syms if s[6].startswith('__floc_')}

    locals_out, globals_out = [], []
    for s in syms:
        name = s[6]
        if name.startswith(('__fend_', '__oend_', '__floc_')):
            continue
        bind = s[1] >> 4
        stype = s[1] & 0xF
        if name in fend and fend[name][0] == s[3] and fend[name][1] >= s[4]:
            s[5] = fend[name][1] - s[4]
            stype = STT_FUNC
            if name in loc_set:
                bind = STB_LOCAL
            s[1] = (bind << 4) | stype
        elif name in oend and oend[name][0] == s[3] and oend[name][1] >= s[4]:
            s[5] = oend[name][1] - s[4]
            stype = STT_OBJECT
            if name in loc_set:
                bind = STB_LOCAL
            s[1] = (bind << 4) | stype
        if bind == STB_LOCAL:
            locals_out.append(s)
        else:
            globals_out.append(s)

    new_syms = locals_out + globals_out
    idx_map = {s[7]: ni for ni, s in enumerate(new_syms)}
    first_global = len(locals_out)

    new_sym_bytes = bytearray()
    for s in new_syms:
        new_sym_bytes += struct.pack('<IBBHQQ', s[0], s[1], s[2], s[3], s[4], s[5])

    # Fail-closed guard: NEVER allow a SHT_NOBITS section (e.g. .data/.rodata
    # accidentally using rb) to carry relocations — ld -r zeroes them to NONE!
    SHT_NOBITS = 8
    for h in shdrs:
        if h[1] == SHT_RELA and h[5] > 0:
            tgt = shdrs[h[7]]
            if tgt[1] == SHT_NOBITS:
                raise RuntimeError(
                    f'{path}: SHT_NOBITS section #{h[7]} has {h[5] // 24} relocations '
                    f'(use initialized zero bytes `db N dup 0`, never `rb`, in .data/.rodata!)'
                )

    # Update all RELA sections pointing to symtab
    for h in shdrs:
        if h[1] == SHT_RELA and h[6] == sym_idx:
            off, sz = h[4], h[5]
            for pos in range(off, off + sz, 24):
                r_off, r_info, r_add = struct.unpack_from('<QQq', data, pos)
                old_si = r_info >> 32
                if old_si in idx_map:
                    r_info = (idx_map[old_si] << 32) | (r_info & 0xFFFFFFFF)
                    struct.pack_into('<QQq', data, pos, r_off, r_info, r_add)

    # Write shrunk symtab in place & update sh_size + sh_info
    data[sym_h[4]:sym_h[4] + len(new_sym_bytes)] = new_sym_bytes
    shdrs[sym_idx][5] = len(new_sym_bytes)
    shdrs[sym_idx][7] = first_global
    struct.pack_into('<IIQQQQIIQQ', data, e_shoff + sym_idx * e_shentsize, *shdrs[sym_idx])
    path.write_bytes(data)


def assemble_obj(src: Path, out: Path, include_dirs: list[str] | None = None,
                 fasm2_bin: str | None = None) -> Path:
    fasm2 = fasm2_bin or os.environ.get('FASM2', FASM2_DEFAULT)
    out.parent.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    inc_list = [str(src.parent)]
    if include_dirs:
        inc_list.extend(include_dirs)
    env['INCLUDE'] = ';'.join(inc_list)
    r = subprocess.run([fasm2, str(src), str(out)], env=env, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'fasm2 failed on {src}:\n{r.stdout}\n{r.stderr}')
    stamp_elf64_obj(out)
    return out


if __name__ == '__main__':
    if len(sys.argv) < 3:
        sys.exit('usage: fasm2_elf_obj.py <in.asm> <out.o> [include_dir...]')
    assemble_obj(Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3:])

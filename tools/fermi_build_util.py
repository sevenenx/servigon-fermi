"""Standalone build, ELF static-hygiene, and line-limit helpers for servigon-fermi."""
import sys
sys.dont_write_bytecode = True

import hashlib
import os
import shutil
import struct
import subprocess
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent


def _find_fasm2() -> Path:
    env = os.environ.get('FASM2')
    if env:
        return Path(env)
    found = shutil.which('fasm2')
    if found:
        return Path(found)
    home_bin = Path.home() / '.local/share/usb-text/fasm2/fasm2'
    if home_bin.is_file():
        return home_bin
    return Path('fasm2')


FASM2 = _find_fasm2()


def _find_loc05() -> str | None:
    for cand in (os.environ.get('LOC05'), shutil.which('loc0.5')):
        if cand and os.path.isfile(cand) and os.access(cand, os.X_OK):
            return cand
    return None


def _find_loc4() -> str | None:
    env = os.environ.get('LOC4')
    if env and os.path.isfile(env):
        return env
    found = shutil.which('loc4')
    if found:
        return found
    if os.path.isfile('/usr/local/bin/loc4'):
        return '/usr/local/bin/loc4'
    return None


def run_loc4(root: Path = DRV_ROOT, limit: int = 200) -> str:
    loc05 = _find_loc05()
    if loc05:
        res = subprocess.run([loc05, '--check', '--limit', str(limit), '--summary',
                              '-e', 'asm,inc,c,h,py,sh', str(root)],
                             capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f'loc0.5 failed (rc={res.returncode}):\n{res.stdout}\n{res.stderr}')
        return res.stdout.strip()
    loc4 = _find_loc4()
    if loc4:
        res = subprocess.run([loc4, '--project-check', str(root)], capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f'Loc4 failed (rc={res.returncode}):\n{res.stdout}\n{res.stderr}')
        return res.stdout.strip()
    exts = {'.c', '.h', '.py', '.sh', '.asm', '.inc'}
    over, total = [], 0
    for p in sorted(root.rglob('*')):
        if not p.is_file() or p.suffix not in exts:
            continue
        if any(part in {'dist', 'logs', '.git', '__pycache__'} for part in p.parts):
            continue
        total += 1
        lines = len(p.read_text(encoding='utf-8', errors='replace').splitlines())
        if lines > limit:
            over.append(f'{p}: {lines} > {limit}')
    if over:
        raise RuntimeError('Line-limit check failed:\n' + '\n'.join(over))
    return f'{total} files; 0 errors; 0 over limit ({limit})'


def verify_elf_static(path: Path, want_type: int | None = None, max_bytes: int | None = None) -> dict:
    raw = path.read_bytes()
    size = len(raw)
    if size < 64 or raw[:4] != b'\x7fELF' or raw[4] != 2 or raw[5] != 1:
        raise AssertionError(f'{path}: not ELF64 little-endian')
    if max_bytes is not None and size > max_bytes:
        raise AssertionError(f'{path}: {size} bytes exceeds limit {max_bytes}')
    e_type, e_machine = struct.unpack_from('<HH', raw, 16)
    if e_machine != 62:
        raise AssertionError(f'{path}: unexpected e_machine={e_machine}')
    if want_type is not None and e_type != want_type:
        raise AssertionError(f'{path}: e_type={e_type} != {want_type}')
    e_phoff, _, _, e_phentsize, e_phnum = struct.unpack_from('<QIHHH', raw, 32)
    rwx = interp = dynamic = 0
    for i in range(e_phnum):
        p_type, p_flags = struct.unpack_from('<II', raw, e_phoff + i * e_phentsize)
        if p_type == 3:
            interp += 1
        elif p_type == 2:
            dynamic += 1
        elif p_type == 1 and (p_flags & 3) == 3:
            rwx += 1
    if interp or dynamic or rwx:
        raise AssertionError(f'{path}: interp={interp} dynamic={dynamic} rwx={rwx}')
    nm = subprocess.run(['nm', '-u', str(path)], capture_output=True, text=True)
    undef = [ln.strip() for ln in nm.stdout.splitlines() if ln.strip()]
    if undef:
        raise AssertionError(f'{path}: undefined symbols present: {undef[:5]}')
    return {
        'name': path.name,
        'bytes': size,
        'sha256': hashlib.sha256(raw).hexdigest(),
        'e_type': e_type,
        'pt_interp': interp,
        'pt_dynamic': dynamic,
        'rwx': rwx,
    }

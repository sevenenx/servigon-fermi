#!/usr/bin/env python3
"""Pure FASM2 Ring-3 Shared Library (.so) & PIE Executable Builder (0 RWX)."""
import subprocess
import sys
import tempfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
DRV_ROOT = TOOLS.parent
DIST_DIR = DRV_ROOT / 'dist'
LIBS_DIR = DRV_ROOT / 'src' / 'libs'
sys.path.insert(0, str(TOOLS))
from fasm2_elf_obj import assemble_obj


def _ensure_dist_dir_inc() -> Path:
    DIST_DIR.mkdir(parents=True, exist_ok=True)
    inc_file = DIST_DIR / '.fermi_dist_dir.inc'
    esc = str(DIST_DIR).replace("'", "''")
    text = f"define FERMI_DEFAULT_DIST_DIR '{esc}'\n"
    if not inc_file.is_file() or inc_file.read_text(encoding='utf-8') != text:
        inc_file.write_text(text, encoding='utf-8')
    return DIST_DIR


def _run(cmd: list[str]) -> None:
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'FASM2 link failed ({r.returncode}): {" ".join(cmd)}\n{r.stdout}\n{r.stderr}')


def check_no_rwx(elf: Path) -> None:
    r = subprocess.run(['readelf', '-lW', str(elf)], capture_output=True, text=True, check=True)
    if ' RWE ' in r.stdout:
        raise RuntimeError(f'RWX segment detected in {elf}')


def build_fasm2_so(out_so: Path, asm_files: list[Path], ldflags: list[str],
                   soname: str | None = None, extra_objs: list[Path] | None = None,
                   include_dirs: list[Path] | None = None) -> Path:
    """Assemble pure FASM2 ELF64 PIC .asm files -> 0-RWX shared object (.so)."""
    out_so.parent.mkdir(parents=True, exist_ok=True)
    inc = [str(LIBS_DIR), str(_ensure_dist_dir_inc())] + ([str(d) for d in include_dirs] if include_dirs else [])
    with tempfile.TemporaryDirectory(prefix='fasm2_so_') as td:
        objs: list[str] = []
        for idx, src in enumerate(asm_files):
            obj = Path(td) / f'{idx:02d}_{src.stem}.o'
            assemble_obj(src, obj, inc)
            objs.append(str(obj))
        if extra_objs:
            objs.extend(str(p) for p in extra_objs)
        cmd = ['gcc', '-shared', '-nostartfiles', '-Wl,-z,noexecstack', '-Wl,-Bsymbolic']
        if soname:
            cmd.append(f'-Wl,-soname,{soname}')
        cmd += objs + ldflags + ['-o', str(out_so)]
        _run(cmd)
    check_no_rwx(out_so)
    return out_so


def build_fasm2_exe(out_exe: Path, asm_files: list[Path], ldflags: list[str],
                    extra_objs: list[Path] | None = None,
                    include_dirs: list[Path] | None = None) -> Path:
    """Assemble pure FASM2 ELF64 PIC .asm files -> 0-RWX PIE executable."""
    out_exe.parent.mkdir(parents=True, exist_ok=True)
    inc = [str(LIBS_DIR), str(_ensure_dist_dir_inc())] + ([str(d) for d in include_dirs] if include_dirs else [])
    with tempfile.TemporaryDirectory(prefix='fasm2_exe_') as td:
        objs: list[str] = []
        for idx, src in enumerate(asm_files):
            obj = Path(td) / f'{idx:02d}_{src.stem}.o'
            assemble_obj(src, obj, inc)
            objs.append(str(obj))
        if extra_objs:
            objs.extend(str(p) for p in extra_objs)
        cmd = ['gcc', '-pie', '-Wl,-z,noexecstack'] + objs + ldflags + ['-o', str(out_exe)]
        _run(cmd)
    check_no_rwx(out_exe)
    return out_exe

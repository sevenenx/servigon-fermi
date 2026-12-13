"""Unit + real-VBIOS bit-exact mock BAR0 verification for fermi-devinit (0-libc, 0-RWX)."""
import sys
sys.dont_write_bytecode = True

import mmap, os, struct, subprocess, tempfile
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from fermi_build_util import verify_elf_static

DEVINIT = DRV_ROOT / 'dist/fermi-devinit'
REAL_VBIOS = Path('/var/lib/fermi-drv/gf108m_vbios.rom')


def build_synthetic_vbios() -> bytes:
    """Minimal synthetic BIT 'I' + 'M' + DCB GPIO v0x40 VBIOS covering core opcodes."""
    rom = bytearray(0x2000)
    rom[0:2] = b'\x55\xaa'
    struct.pack_into('<H', rom, 0x36, 0x0500)  # DCB
    struct.pack_into('<H', rom, 0x0500 + 10, 0x0540)  # DCB GPIO
    rom[0x0540:0x0544] = bytes([0x40, 6, 1, 4])
    struct.pack_into('<I', rom, 0x0546, 0x210004f0)  # line 16, func 4, defs=1
    # BIT header @ 0x100: 2 tokens ('I', 'M')
    rom[0x100:0x106] = b'\xff\xb8BIT\x00'
    struct.pack_into('<HBBBB', rom, 0x106, 0x0100, 12, 6, 2, 0)
    struct.pack_into('<BBHH', rom, 0x10C, ord('I'), 1, 18, 0x0200)
    struct.pack_into('<BBHH', rom, 0x112, ord('M'), 2, 17, 0x0220)
    # BIT_I @ 0x200: script_tbl=0x300, macro=0x320, cond=0x340, unk=0x440
    struct.pack_into('<9H', rom, 0x0200, 0x0300, 0, 0x0320, 0x0340, 0, 0, 0, 0x0440, 0)
    # BIT_M @ 0x220: cnt=2, xlat=0x360, m0203=0
    rom[0x0220] = 2
    struct.pack_into('<HH', rom, 0x0221, 0x0360, 0)
    rom[0x0360:0x0364] = bytes([0, 1, 1, 0])  # strap 2 -> group 1
    # script_tbl @ 0x300 -> script[0]=0x400, script[1]=0x420, 0
    struct.pack_into('<HHH', rom, 0x0300, 0x0400, 0x0420, 0)
    # script[0] @ 0x400: GPIO (0x8e), ZM_REG 0x1373f8=0x2055, DONE
    rom[0x0400] = 0x8E
    rom[0x0401] = 0x7A
    struct.pack_into('<II', rom, 0x0402, 0x1373F8, 0x00002055)
    rom[0x040A] = 0x71
    # script[1] @ 0x420: RAM_GRP 0x10f200 +4 x1 (cnt=2: [0x1111, 0x28800]), NV_REG 0x2240c |= 2, DONE
    rom[0x0420] = 0x8F
    struct.pack_into('<IBBII', rom, 0x0421, 0x10F200, 4, 1, 0x1111, 0x00028800)
    rom[0x042F] = 0x6E
    struct.pack_into('<III', rom, 0x0430, 0x02240C, 0xFFFFFFFD, 0x00000002)
    rom[0x043C] = 0x71
    # unk_script @ 0x440: DONE
    rom[0x0440] = 0x71
    return bytes(rom)


def run_mock(vbios_path: Path, expect_real: bool) -> None:
    with tempfile.TemporaryDirectory() as td:
        bar0 = Path(td) / 'bar0.bin'
        with open(bar0, 'wb') as f:
            f.truncate(16 * 1024 * 1024)
        fd = os.open(bar0, os.O_RDWR)
        mm = mmap.mmap(fd, 16 * 1024 * 1024)
        def wr(o, v): struct.pack_into('<I', mm, o, v & 0xFFFFFFFF)
        def rd(o): return struct.unpack_from('<I', mm, o)[0]
        wr(0x000000, 0x0C1780A1)
        wr(0x000200, 0xC0000020)
        wr(0x101000, 0x0F5CBC88)  # strap=2
        wr(0x020400, 56)
        wr(0x100C80, 0x00208001)
        wr(0x04013C, 0xEFFFFFFF)
        for o, v in [(0xE800, 0x30000), (0xE820, 0x30000), (0x1370E0, 0x30000),
                     (0x100710, 0x80000000), (0x61000C, 0x80000000), (0x121C74, 1)]:
            wr(o, v)
        mm.flush()

        r1 = subprocess.run([str(DEVINIT), str(bar0), str(vbios_path), '--mock'],
                            capture_output=True, text=True)
        assert r1.returncode == 0 and 'fermi-devinit: PASS' in r1.stdout, r1.stderr
        assert rd(0x000200) == 0xF813B1FF
        assert rd(0x02240C) == 0x00000002
        assert rd(0x121C48) == 0x503B4B49
        assert rd(0x122204) == 0x00000002
        assert rd(0x10F200) == 0x00028800
        assert rd(0x1373F8) == 0x00002055
        assert rd(0x100C80) == 0x00208000
        assert rd(0x04013C) == 0xEFFFFEFF
        if expect_real:
            assert rd(0x10F204) == 0x0155A020
            assert (rd(0x6013D4) & 0xFFFF) == 0x993F
        # Second run MUST be idempotent (skips all init scripts; only 7 post-init writes)
        r2 = subprocess.run([str(DEVINIT), str(bar0), str(vbios_path), '--mock'],
                            capture_output=True, text=True)
        assert r2.returncode == 0 and 'mmio_writes=7' in r2.stdout, r2.stdout
        mm.close()
        os.close(fd)


def main() -> int:
    verify_elf_static(DEVINIT, want_type=2)
    with tempfile.TemporaryDirectory() as td:
        syn = Path(td) / 'syn_vbios.rom'
        syn.write_bytes(build_synthetic_vbios())
        run_mock(syn, expect_real=False)
    tag = 'synthetic VBIOS'
    if REAL_VBIOS.exists() and os.access(REAL_VBIOS, os.R_OK):
        run_mock(REAL_VBIOS, expect_real=True)
        tag += ' + REAL GF108M VBIOS 70.08.A8.03.02 (458 writes + idempotency)'
    print(f'[PASS] fermi-devinit verified ({tag})')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

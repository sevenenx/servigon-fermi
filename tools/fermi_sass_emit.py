"""Low-level 64-bit NVIDIA Fermi (GF108 sm_21) SASS instruction encoders for fermi_cc v2."""
import sys
sys.dont_write_bytecode = True

import struct

PT, CC, RZ = 7 << 10, 0x1E0, 63


def f32_bits(v: float) -> int:
    return struct.unpack('<I', struct.pack('<f', float(v)))[0]


def s2r(rd: int, sr: int) -> int:
    return 0x2C00000000000004 | PT | (rd << 14) | (sr << 26)


def mov32i(rd: int, imm: int) -> int:
    return 0x1800000000000002 | PT | CC | (rd << 14) | ((imm & 0xFFFFFFFF) << 26)


def ldc32(rd: int, off: int) -> int:
    return 0x1400000000000006 | PT | 0x80 | (rd << 14) | (RZ << 20) | (off << 26)


def ldc64(rd: int, off: int) -> int:
    return 0x1400000000000006 | PT | 0xA0 | (rd << 14) | (RZ << 20) | (off << 26)


def imad(rd: int, ra: int, rb: int, rc: int) -> int:
    return 0x2000000000000003 | PT | (rd << 14) | (ra << 20) | (rb << 26) | (rc << 49)


def shl(rd: int, ra: int, sh: int) -> int:
    return 0x6000000000000003 | PT | 0xC00000000000 | (rd << 14) | (ra << 20) | (sh << 26)


def shr(rd: int, ra: int, sh: int) -> int:
    return 0x5800000000000003 | PT | 0xC00000000000 | (rd << 14) | (ra << 20) | (sh << 26)


def iadd_cc(rd: int, ra: int, rb: int) -> int:
    return 0x4800000000000003 | PT | (1 << 48) | (rd << 14) | (ra << 20) | (rb << 26)


def iadd_x(rd: int, ra: int, rb: int) -> int:
    return 0x4800000000000003 | PT | (1 << 6) | (rd << 14) | (ra << 20) | (rb << 26)


def isetp_ge(pd: int, ra: int, rb: int) -> int:
    return 0x1800000000000003 | PT | 0xE000000000000 | (7 << 14) | (pd << 17) | (ra << 20) | (rb << 26) | (6 << 55)


def exit_p(p: int) -> int:
    return 0x8000000000000007 | (p << 10) | CC


def exit_uncond() -> int:
    return 0x8000000000000007 | PT | CC


def ld32(rd: int, ra: int) -> int:
    return 0x8400000000000005 | PT | 0x80 | (rd << 14) | (ra << 20)


def st32(ra: int, rs: int) -> int:
    return 0x9400000000000005 | PT | 0x80 | (rs << 14) | (ra << 20)


def i2f_u32(rd: int, ra: int) -> int:
    # I2F.F32.U32 rd, ra (envytools gf100.c: 0x1800000000000004 | sub=0x28<<48? Use exact Mesa/envytools!)
    return 0x1800000008800004 | PT | (rd << 14) | (ra << 26)


def fadd(rd: int, ra: int, rb: int, flags: int = 0) -> int:
    return 0x5000000000000000 | PT | flags | (rd << 14) | (ra << 20) | (rb << 26)


def fmul(rd: int, ra: int, rb: int) -> int:
    return 0x5800000000000000 | PT | (rd << 14) | (ra << 20) | (rb << 26)


def ffma(rd: int, ra: int, rb: int, rc: int) -> int:
    return 0x3000000000000000 | PT | (rd << 14) | (ra << 20) | (rb << 26) | (rc << 49)


def fmin(rd: int, ra: int, rb: int) -> int:
    return 0x0800000000000000 | PT | 0x000E000000000000 | (rd << 14) | (ra << 20) | (rb << 26)


def fmax(rd: int, ra: int, rb: int) -> int:
    return 0x0800000000000000 | PT | 0x001E000000000000 | (rd << 14) | (ra << 20) | (rb << 26)


def mufu(rd: int, ra: int, sub: int) -> int:
    return 0xC800000000000000 | PT | sub | (rd << 14) | (ra << 20)


def preex2(rd: int, ra: int) -> int:
    return 0x6000000000000020 | PT | (rd << 14) | (ra << 26)

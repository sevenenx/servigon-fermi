"""Virtual GF108 (Fermi sm_21) SASS verifier, mini-SM interpreter & PFIFO simulator."""
import sys
sys.dont_write_bytecode = True

import struct


def _sext(val: int, bits: int) -> int:
    sign = 1 << (bits - 1)
    return (val ^ sign) - sign


def verify_sass_vectors(raw: bytes) -> int:
    """Bit-exact check of all 49 sm_21 instructions against envytools/gf100.c."""
    words = struct.unpack(f'<{len(raw)//8}Q', raw)
    assert len(words) == 49, f'expected 49 vectors, got {len(words)}'
    pt, cc = (7 << 10), 0x1E0
    expected = [
        0x4000000000000004 | pt | cc,                                                 # 0 NOP
        0x8000000000000007 | pt | cc,                                                 # 1 EXIT
        0x8000000000000007 | (0 << 10) | cc,                                          # 2 @P0 EXIT
        0x2800000000000004 | pt | cc | (1 << 14) | (2 << 26),                         # 3 MOV
        0x1800000000000002 | pt | cc | (3 << 14) | (0x12345678 << 26),                # 4 MOV32I
        0x2C00000000000004 | pt | (4 << 14) | (0x21 << 26),                           # 5 S2R
        0x1400000000000006 | pt | 0x80 | (5 << 14) | (63 << 20) | (0x18 << 26),       # 6 LDC.32
        0x1400000000000006 | pt | 0xA0 | (6 << 14) | (63 << 20) | (0x20 << 26) | (1 << 42),  # 7 LDC.64
        0x4800000000000003 | pt | (7 << 14) | (8 << 20) | (9 << 26),                  # 8 IADD
        0x4800000000000003 | pt | (1 << 48) | (7 << 14) | (8 << 20) | (9 << 26),      # 9 IADD.CC
        0x4800000000000003 | pt | (1 << 6) | (7 << 14) | (8 << 20) | (9 << 26),       # 10 IADD.X
        0x4800000000000003 | pt | 0xC00000000000 | (7 << 14) | (8 << 20) | (0x10 << 26),  # 11 IADD imm
        0x2000000000000003 | pt | (10 << 14) | (11 << 20) | (12 << 26) | (13 << 49),  # 12 IMAD
        0x6000000000000003 | pt | 0xC00000000000 | (14 << 14) | (15 << 20) | (3 << 26),  # 13 SHL
        0x5800000000000003 | pt | 0xC00000000000 | (14 << 14) | (15 << 20) | (29 << 26),  # 14 SHR.U32
        0x1800000000000003 | pt | 0xE000000000000 | (7 << 14) | (1 << 17) | (4 << 20) | (5 << 26) | (6 << 55),  # 15 ISETP
        0x5000000000000000 | pt | (16 << 14) | (17 << 20) | (18 << 26),               # 16 FADD
        0x5800000000000000 | pt | (16 << 14) | (17 << 20) | (18 << 26),               # 17 FMUL
        0x3000000000000000 | pt | (16 << 14) | (17 << 20) | (18 << 26) | (19 << 49),  # 18 FFMA
        0x4800000000000001 | pt | (20 << 14) | (22 << 20) | (24 << 26),               # 19 DADD
        0x5000000000000001 | pt | (20 << 14) | (22 << 20) | (24 << 26),               # 20 DMUL
        0x2000000000000001 | pt | (20 << 14) | (22 << 20) | (24 << 26) | (26 << 49),  # 21 DFMA
        0x8400000000000005 | pt | 0x80 | (28 << 14) | (20 << 20) | (0x10 << 26),      # 22 LD.E.32
        0x8400000000000005 | pt | 0xA0 | (28 << 14) | (20 << 20) | (0x20 << 26),      # 23 LD.E.64
        0x9400000000000005 | pt | 0x80 | (28 << 14) | (20 << 20) | (0x10 << 26),      # 24 ST.E.32
        0x9400000000000005 | pt | 0xA0 | (28 << 14) | (20 << 20) | (0x20 << 26),      # 25 ST.E.64
        0x4000000000000007 | pt | cc | (8 << 26),                                     # 26 BRA +8
        0x4000000000000004 | pt | cc,                                                 # 27 NOP
        0x4000000000000007 | (0 << 10) | (1 << 13) | cc | (((-29 * 8) & 0xFFFFFF) << 26),  # 28 @!P0 BRA
        0xE000000000000025 | pt,                                                      # 29 MEMBAR.GL
        0xE000000000000045 | pt,                                                      # 30 MEMBAR.SYS
        0xC100000000000005 | pt | 0x80 | (18 << 14) | (7 << 20) | (0x10 << 26),       # 31 LDS.32
        0xC100000000000005 | pt | 0xA0 | (18 << 14) | (7 << 20) | (0x800 << 26),      # 32 LDS.64
        0xC900000000000005 | pt | 0x80 | (19 << 14) | (6 << 20) | (0x400 << 26),      # 33 STS.32
        0xC900000000000005 | pt | 0xA0 | (20 << 14) | (6 << 20) | (0x800 << 26),      # 34 STS.64
        0x50EEC000000FDC04,                                                           # 35 BAR.SYNC 0
        0x8400000000000005 | pt | 0xC0 | (16 << 14) | (20 << 20) | (0x40 << 26),      # 36 LD.E.128
        0x9400000000000005 | pt | 0xC0 | (16 << 14) | (20 << 20) | (0x40 << 26),      # 37 ST.E.128
        0xC100000000000005 | pt | 0xC0 | (16 << 14) | (7 << 20) | (0x100 << 26),      # 38 LDS.128
        0xC900000000000005 | pt | 0xC0 | (20 << 14) | (6 << 20) | (0x200 << 26),      # 39 STS.128
        0x0800000000000000 | pt | 0x001E000000000000 | (1 << 14) | (2 << 20) | (63 << 26),  # 40 FMAX
        0x0800000000000000 | pt | 0x000E000000000000 | (1 << 14) | (2 << 20) | (3 << 26),   # 41 FMIN
        0xC800000010000000 | pt | (4 << 14) | (5 << 20),                              # 42 MUFU.RCP
        0x6800000000000003 | pt | 0xC00000000000 | (6 << 14) | (7 << 20) | (3 << 26),       # 43 LOP.AND
        0x6800000000000083 | pt | 0xC00000000000 | (8 << 14) | (9 << 20) | (0x2100 << 26),  # 44 LOP.XOR
        0x5000000000000100 | pt | (10 << 14) | (11 << 20) | (12 << 26),                     # 45 FSUB
        0x5000000000000200 | pt | (10 << 14) | (11 << 20) | (63 << 26),                     # 46 FNEG
        0x6000000000000020 | pt | (10 << 14) | (11 << 26),                                  # 47 RRO.EX2
        0x8213C00000000106 | pt | (16 << 14) | (14 << 20) | (63 << 26),                     # 48 TEX.2D
    ]
    for i, (got, exp) in enumerate(zip(words, expected)):
        assert got == exp, f'SASS vector [{i}] mismatch: got={got:#018x} exp={exp:#018x}'
    return len(words)


def run_sm21_thread(code: bytes, cb0: bytes, gmem: bytearray, gbase: int,
                    ctaid: int, ntid: int, tid: int) -> None:
    """Mini GF108 sm_21 SASS thread interpreter for end-to-end kernel verification."""
    insns = struct.unpack(f'<{len(code)//8}Q', code)
    r = [0] * 64
    p = [False] * 7 + [True]
    carry, pc = 0, 0
    sregs = {0x21: tid, 0x25: ctaid, 0x29: ntid}
    while 0 <= pc < len(insns):
        w = insns[pc]
        pc += 1
        r[63] = 0
        pred = p[(w >> 10) & 7]
        if (w >> 13) & 1:
            pred = not pred
        if not pred:
            continue
        typ, op = w & 7, (w >> 58) & 0x3F
        rd, ra, rb, rc = (w >> 14) & 63, (w >> 20) & 63, (w >> 26) & 63, (w >> 49) & 63
        if typ == 7 and (w >> 59) == 0x10:  # EXIT
            return
        elif typ == 4 and (w >> 58) == 0x0B:  # S2R
            r[rd] = sregs[(w >> 26) & 0xFF]
        elif typ == 2 and (w >> 59) == 0x03:  # MOV32I
            r[rd] = (w >> 26) & 0xFFFFFFFF
        elif typ == 6 and (w >> 58) == 0x05:  # LDC
            off = (w >> 26) & 0xFFFF
            sz = w & 0xE0
            if sz == 0x80:
                r[rd] = struct.unpack_from('<I', cb0, off)[0]
            elif sz == 0xA0:
                r[rd], r[rd + 1] = struct.unpack_from('<II', cb0, off)
        elif typ == 3 and (w >> 59) == 0x03:  # ISETP.U32
            cmp_op = (w >> 55) & 0xF
            pd, pn = (w >> 17) & 7, (w >> 14) & 7
            res = {1: r[ra] < r[rb], 2: r[ra] == r[rb], 3: r[ra] <= r[rb],
                   4: r[ra] > r[rb], 5: r[ra] != r[rb], 6: r[ra] >= r[rb]}[cmp_op]
            if pd < 7:
                p[pd] = res
            if pn < 7:
                p[pn] = not res
        elif typ == 3 and (w >> 59) == 0x04:  # IMAD
            r[rd] = (r[ra] * r[rb] + r[rc]) & 0xFFFFFFFF
        elif typ == 3 and (w >> 59) == 0x09:  # IADD / IADD.CC / IADD.X
            bval = _sext((w >> 26) & 0xFFFFF, 20) if ((w >> 46) & 3) == 3 else r[rb]
            cin = carry if (w & (1 << 6)) else 0
            s = r[ra] + bval + cin
            r[rd] = s & 0xFFFFFFFF
            if w & (1 << 48):
                carry = 1 if s > 0xFFFFFFFF else 0
        elif typ == 3 and (w >> 59) == 0x0C:  # SHL
            r[rd] = (r[ra] << ((w >> 26) & 0x1F)) & 0xFFFFFFFF
        elif typ == 3 and (w >> 59) == 0x0B:  # SHR.U32
            r[rd] = (r[ra] & 0xFFFFFFFF) >> ((w >> 26) & 0x1F)
        elif typ == 1 and (w >> 59) == 0x04:  # DFMA
            va = struct.unpack('<d', struct.pack('<II', r[ra], r[ra + 1]))[0]
            vb = struct.unpack('<d', struct.pack('<II', r[rb], r[rb + 1]))[0]
            vc = struct.unpack('<d', struct.pack('<II', r[rc], r[rc + 1]))[0]
            r[rd], r[rd + 1] = struct.unpack('<II', struct.pack('<d', va * vb + vc))
        elif typ == 5 and (w >> 58) in (0x21, 0x25):  # LD.E / ST.E
            addr = ((r[ra + 1] << 32) | r[ra]) + _sext((w >> 26) & 0xFFFFFFFF, 32) - gbase
            sz = w & 0xE0
            if (w >> 58) == 0x21:  # LD.E
                if sz == 0x80:
                    r[rd] = struct.unpack_from('<I', gmem, addr)[0]
                elif sz == 0xA0:
                    r[rd], r[rd + 1] = struct.unpack_from('<II', gmem, addr)
            else:  # ST.E
                if sz == 0x80:
                    struct.pack_into('<I', gmem, addr, r[rd])
                elif sz == 0xA0:
                    struct.pack_into('<II', gmem, addr, r[rd], r[rd + 1])
        elif typ == 5 and (w >> 58) == 0x38:  # MEMBAR
            continue
        else:
            raise AssertionError(f'Unhandled sm_21 word at pc={pc-1}: {w:#018x} (typ={typ} op={op:#x})')


def sim_selftest_dump(raw: bytes) -> dict:
    """Validate 40-bit MMU PDE/PTE, GPFIFO IB entry, and simulate GF100 pushbuffer."""
    magic = raw[:8]
    assert magic == b'FERM0001', f'bad dump magic: {magic!r}'
    pde, pte0, pte1, pte2, ib, spt_phys, pb_dw, wmask = struct.unpack_from('<QQQQQQII', raw, 8)
    assert wmask == 7, f'walk_mask={wmask}'
    assert (pde & (1 << 32)) and ((pde >> 2) & 3) == 3, f'bad PDE: {pde:#x}'
    assert ((pde >> 36) << 12) == spt_phys, 'PDE SPT_ADDRESS mismatch'
    # Verify PTE targets & 40-bit physical addresses
    for pte, exp_phys, exp_tgt in (
        (pte0, 0x00100000, 0),
        (pte1, 0x00200000, 0),
        (pte2, 0x140000000, 2),
    ):
        assert (pte & 1) == 1
        assert (((pte >> 4) & 0x0FFFFFFF) << 12) == exp_phys
        assert ((pte >> 33) & 3) == exp_tgt
    # Verify 64-bit GPFIFO IB entry
    ib_lo, ib_hi = ib & 0xFFFFFFFF, ib >> 32
    ib_va = ((ib_hi & 0xFF) << 32) | (ib_lo & 0xFFFFFFFC)
    ib_sz = (ib_hi >> 10) & 0x1FFFFF
    assert ib_va == 0x20002800 and ib_sz == pb_dw, f'bad IB va={ib_va:#x} sz={ib_sz}'
    # Decode & simulate pushbuffer methods
    pb = struct.unpack_from(f'<{pb_dw}I', raw, 64)
    state: dict[tuple[int, int], int] = {}
    cb_words: list[int] = []
    i = 0
    while i < len(pb):
        hdr = pb[i]
        i += 1
        mode, cnt, subch, mthd = (hdr >> 29) & 7, (hdr >> 16) & 0x1FFF, (hdr >> 13) & 7, (hdr & 0xFFF) << 2
        assert mode in (1, 3), f'unexpected pb mode {mode}'
        for k in range(cnt):
            cur = mthd + (k * 4 if mode == 1 else 0)
            val = pb[i]
            i += 1
            state[(subch, cur)] = val
            if (subch, cur) == (0, 0x2390):
                cb_words.append(val)
    assert state[(2, 0x0000)] == 0x9039 and state[(2, 0x0300)] == 0x110
    assert state[(2, 0x031C)] == 4096 and state[(2, 0x0320)] == 1
    assert state[(0, 0x0000)] == 0x90C0 and state[(0, 0x0368)] == 0x1000
    assert state[(0, 0x0250)] == 32 and state[(0, 0x029C)] == 0 and state[(0, 0x0360)] == 1
    assert state[(0, 0x0238)] == 0x00010004 and state[(0, 0x03AC)] == 0x00010020
    assert state[(0, 0x160C)] == 0x20000000 and state[(0, 0x1694)] == 1
    assert state[(0, 0x1B04)] == 0x20002F00 and state[(0, 0x1B08)] == 0xCAFEBABE
    assert len(cb_words) == 8 and struct.unpack('<d', struct.pack('<II', cb_words[4], cb_words[5]))[0] == 2.5
    return {'pb_dwords': pb_dw, 'methods': len(state), 'cb0_words': len(cb_words)}

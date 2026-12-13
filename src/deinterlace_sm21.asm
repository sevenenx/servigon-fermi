; =============================================================================
; deinterlace_sm21.asm - GPU Bob/Weave Deinterlacer (4 Y-pixels/thread on GF108M)
; Even lines: copied verbatim from top field. Odd lines: (top[y-1]+top[y+1]+2*bot[y])/4
; via branchless SWAR byte averaging (zero FP overhead, 100% coalesced 32-bit I/O!).
; CB0: [0x00]=src_va(u64), [0x08]=dst_va(u64), [0x10]=w(u32), [0x14]=h(u32),
;      [0x18]=stride(u32), [0x1C]=mode(u32: 0=bob, 1=weave-blend)
; Grid: ((w/4 + 15)/16, (h + 7)/8, 1), Block: (16, 8, 1)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  4
    nv_iadd        0,  0,  1                 ; r0 = qx
    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  3
    nv_iadd        2,  2,  3                 ; r2 = y

    nv_ldc32       4,  0,  0x0010            ; w
    nv_shr_u32_imm 4,  4,  2
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 4
    nv_exit_p      0,  0
    nv_ldc32       5,  0,  0x0014            ; h
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 5
    nv_exit_p      0,  0

    nv_ldc32       6,  0,  0x0018            ; stride
    nv_shl_imm     7,  0,  2                 ; qx * 4
    nv_imad        10, 2,  6,  7             ; cur_off = y * stride + qx * 4
    nv_ldc64       8,  0,  0x0000            ; src_va
    nv_iadd_cc     8,  8,  10
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      12, 8,  0                 ; r12 = cur 4 bytes

    ; Check if y is even or y == h-1 -> direct copy
    nv_lop_and_imm 13, 2,  1
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 13, NV_RZ
    nv_bra_p       0,  0,  .store_out
    nv_iadd_imm    14, 2,  1                 ; y + 1
    nv_isetp_u32   NV_CMP_GE, 0, 7, 14, 5
    nv_bra_p       0,  0,  .store_out

    ; Load prev row (y-1) and next row (y+1)
    nv_mov32i      15, 0xFFFFFFFF            ; -1
    nv_iadd        15, 2,  15                ; y - 1
    nv_imad        16, 15, 6,  7
    nv_ldc64       18, 0,  0x0000
    nv_iadd_cc     18, 18, 16
    nv_iadd_x      19, 19, NV_RZ
    nv_ld_e32      20, 18, 0                 ; r20 = top(y-1)

    nv_imad        16, 14, 6,  7
    nv_ldc64       18, 0,  0x0000
    nv_iadd_cc     18, 18, 16
    nv_iadd_x      19, 19, NV_RZ
    nv_ld_e32      21, 18, 0                 ; r21 = top(y+1)

    ; SWAR byte average: avg(a, b) = (a & b) + (((a ^ b) & 0xFEFEFEFE) >> 1)
    nv_mov32i      24, 0xFEFEFEFE
    nv_lop_and     22, 20, 21
    nv_lop_xor     23, 20, 21
    nv_lop_and     23, 23, 24
    nv_shr_u32_imm 23, 23, 1
    nv_iadd        25, 22, 23                ; r25 = bob = avg(y-1, y+1)

    ; If mode == 0 (bob), output r25; else weave-blend avg(bob, cur)
    nv_ldc32       26, 0,  0x001C            ; mode
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 26, NV_RZ
    nv_mov         12, 25
    nv_bra_p       0,  0,  .store_out
    nv_ld_e32      27, 8,  0                 ; cur
    nv_lop_and     22, 25, 27
    nv_lop_xor     23, 25, 27
    nv_lop_and     23, 23, 24
    nv_shr_u32_imm 23, 23, 1
    nv_iadd        12, 22, 23

.store_out:
    nv_ldc64       8,  0,  0x0008            ; dst_va
    nv_iadd_cc     8,  8,  10
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e32      8,  0,  12
    nv_exit

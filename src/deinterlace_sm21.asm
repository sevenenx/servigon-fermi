; =============================================================================
; deinterlace_sm21.asm - Turbo 128-bit Bob/Weave Deinterlacer + Fused UV Copy
; 16 Y-pixels/thread (LD.E.128/ST.E.128) + optional fused NV12 UV plane copy!
; CB0: [0x00]=src_va(u64), [0x08]=dst_va(u64), [0x10]=w(u32), [0x14]=h(u32),
;      [0x18]=stride(u32), [0x1C]=mode(u32: bit0=weave, bit1=copy_nv12_uv)
; Grid: ((w/16 + 15)/16, (h + 7)/8, 1), Block: (16, 8, 1)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro swar_avg4 rOut, rA, rB
    nv_lop_and     28, rA, rB
    nv_lop_xor     29, rA, rB
    nv_lop_and     29, 29, 24
    nv_shr_u32_imm 29, 29, 1
    nv_iadd        rOut, 28, 29
end macro

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  5                 ; blockDim.x = 32 (full warp = 1 row!)
    nv_iadd        0,  0,  1                 ; r0 = vx (16-pixel chunk x)
    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  2                 ; blockDim.y = 4
    nv_iadd        2,  2,  3                 ; r2 = y

    nv_ldc32       4,  0,  0x0010            ; w
    nv_shr_u32_imm 4,  4,  4                 ; w / 16
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 4
    nv_exit_p      0,  0
    nv_ldc32       5,  0,  0x0014            ; h
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 5
    nv_exit_p      0,  0

    nv_ldc32       6,  0,  0x0018            ; stride
    nv_shl_imm     7,  0,  4                 ; vx * 16
    nv_imad        10, 2,  6,  7             ; cur_off = y * stride + vx * 16
    nv_ldc64       30, 0,  0x0000            ; src_va base (r30:r31)
    nv_iadd_cc     8,  30, 10
    nv_iadd_x      9,  31, NV_RZ
    nv_ld_e128     12, 8,  0                 ; r12..r15 = cur 16 Y bytes

    ; Even row or bottom row (y == h-1) -> direct 128-bit store
    nv_lop_and_imm 11, 2,  1
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 11, NV_RZ
    nv_bra_p       0,  0,  .store_out
    nv_iadd_imm    11, 2,  1
    nv_isetp_u32   NV_CMP_GE, 0, 7, 11, 5
    nv_bra_p       0,  0,  .store_out

    ; Load top(y-1) into r16..r19 and bot(y+1) into r20..r23
    nv_mov32i      11, 0xFFFFFFFF
    nv_lop_xor     11, 6,  11
    nv_iadd_imm    11, 11, 1                 ; -stride
    nv_iadd        11, 10, 11                ; cur_off - stride
    nv_iadd_cc     8,  30, 11
    nv_iadd_x      9,  31, NV_RZ
    nv_ld_e128     16, 8,  0

    nv_iadd        11, 10, 6                 ; cur_off + stride
    nv_iadd_cc     8,  30, 11
    nv_iadd_x      9,  31, NV_RZ
    nv_ld_e128     20, 8,  0

    ; Compute bob = avg(top, bot) into r16..r19
    nv_mov32i      24, 0xFEFEFEFE
    swar_avg4      16, 16, 20
    swar_avg4      17, 17, 21
    swar_avg4      18, 18, 22
    swar_avg4      19, 19, 23

    ; bit0 == 0 (bob): r16..r19; bit0 == 1 (weave): avg(bob, cur)
    nv_ldc32       25, 0,  0x001C
    nv_lop_and_imm 25, 25, 1
    nv_isetp_u32   NV_CMP_NE, 0, 7, 25, NV_RZ
    nv_bra_p       0,  0,  .weave
    nv_mov         12, 16
    nv_mov         13, 17
    nv_mov         14, 18
    nv_mov         15, 19
    nv_bra         .store_out

.weave:
    swar_avg4      12, 16, 12
    swar_avg4      13, 17, 13
    swar_avg4      14, 18, 14
    swar_avg4      15, 19, 15

.store_out:
    nv_ldc64       8,  0,  0x0008            ; dst_va
    nv_iadd_cc     8,  8,  10
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e128     8,  0,  12

    ; Fused 128-bit NV12 UV plane copy when (mode & 2) && y < h/2 (zero M2MF overhead!)
    nv_ldc32       25, 0,  0x001C
    nv_lop_and_imm 25, 25, 2
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 25, NV_RZ
    nv_exit_p      0,  0
    nv_shr_u32_imm 26, 5,  1                 ; h / 2
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 26
    nv_exit_p      0,  0
    nv_imad        11, 5,  6,  10            ; uv_off = h * stride + cur_off
    nv_iadd_cc     8,  30, 11
    nv_iadd_x      9,  31, NV_RZ
    nv_ld_e128     12, 8,  0
    nv_ldc64       8,  0,  0x0008
    nv_iadd_cc     8,  8,  11
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e128     8,  0,  12
    nv_exit

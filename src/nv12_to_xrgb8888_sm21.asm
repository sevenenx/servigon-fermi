; =============================================================================
; nv12_to_xrgb8888_sm21.asm - Turbo 4x2 Shared-Chroma BT.709 NV12 -> XRGB8888
; Processes 8 pixels (4x2 block) per thread, <= 32 GPRs, 2x fewer UV loads &
; chroma transforms, 2x 128-bit coalesced stores (ST.E.128)!
; CB0: [0x00]=y_va(u64), [0x08]=uv_va(u64), [0x10]=dst_va(u64),
;      [0x18]=w(u32), [0x1C]=h(u32), [0x20]=y_stride(u32), [0x24]=uv_stride(u32),
;      [0x28]=dst_stride(u32) (bytes)
; Grid: ((w/4 + 15)/16, (h/2 + 7)/8, 1), Block: (16, 8, 1)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro yuv_pair_chroma
    nv_fmul        25, 18, 29                ; dR =  1.792741 * Vc
    nv_fmul        26, 19, 28                ; dG = -0.213249 * Uc
    nv_ffma        26, 20, 29, 26            ;    + -0.532909 * Vc
    nv_fmul        27, 21, 28                ; dB =  2.112402 * Uc
end macro

macro yuv_pix_fast rOut
    nv_i2f_s32     28, 1
    nv_ffma        28, 28, 17, 16            ; Yf in [0..1]
    nv_fadd_sat    29, 28, 25                ; R = clamp(Yf + dR, 0, 1)
    nv_fadd_sat    30, 28, 26                ; G = clamp(Yf + dG, 0, 1)
    nv_fadd_sat    31, 28, 27                ; B = clamp(Yf + dB, 0, 1)
    nv_fmul        29, 29, 22                ; * 255.0f
    nv_fmul        30, 30, 22
    nv_fmul        31, 31, 22
    nv_f2i_s32     29, 29
    nv_f2i_s32     30, 30
    nv_f2i_s32     31, 31
    nv_shl_imm     29, 29, 16
    nv_shl_imm     30, 30, 8
    nv_lop_or      rOut, 31, 23
    nv_lop_or      rOut, rOut, 29
    nv_lop_or      rOut, rOut, 30
end macro

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  5                 ; blockDim.x = 32 (100% single-row warp!)
    nv_iadd        0,  0,  1                 ; r0 = qx (quad x = x / 4)
    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  2                 ; blockDim.y = 4
    nv_iadd        2,  2,  3                 ; r2 = ry (row pair = y / 2)

    nv_ldc32       4,  0,  0x0018            ; w
    nv_shr_u32_imm 4,  4,  2                 ; w / 4
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 4
    nv_exit_p      0,  0
    nv_ldc32       5,  0,  0x001C            ; h
    nv_shr_u32_imm 5,  5,  1                 ; h / 2
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 5
    nv_exit_p      0,  0

    ; Load 4 top Y bytes (y0=2*ry -> r10) and 4 bot Y bytes (y0+1 -> r11)
    nv_ldc32       6,  0,  0x0020            ; y_stride
    nv_shl_imm     7,  0,  2                 ; qx * 4
    nv_shl_imm     1,  2,  1                 ; y0 = ry * 2
    nv_imad        3,  1,  6,  7             ; y0 * y_stride + qx * 4
    nv_ldc64       8,  0,  0x0000            ; y_va
    nv_iadd_cc     8,  8,  3
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      10, 8,  0                 ; r10 = Y_top[0..3]
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      11, 8,  0                 ; r11 = Y_bot[0..3] (odd row y0+1)

    ; Optional fused bob/weave deinterlace on odd row (CB0[0x2C]: bit0=en, bit1=weave)
    nv_ldc32       25, 0,  0x002C
    nv_lop_and_imm 26, 25, 1
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 26, NV_RZ
    nv_bra_p       0,  0,  .no_deint
    nv_iadd_imm    26, 2,  1                 ; ry + 1
    nv_isetp_u32   NV_CMP_GE, 0, 7, 26, 5
    nv_bra_p       0,  0,  .no_deint
    nv_iadd_cc     8,  8,  6                 ; row y0 + 2
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      26, 8,  0                 ; r26 = Y_next (y0+2)
    nv_mov32i      24, 0xFEFEFEFE
    nv_lop_and     27, 10, 26
    nv_lop_xor     28, 10, 26
    nv_lop_and     28, 28, 24
    nv_shr_u32_imm 28, 28, 1
    nv_iadd        27, 27, 28                ; r27 = bob = avg(Y_top, Y_next)
    nv_lop_and_imm 25, 25, 2
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 25, NV_RZ
    nv_bra_p       0,  0,  .use_bob
    nv_lop_and     28, 27, 11
    nv_lop_xor     29, 27, 11
    nv_lop_and     29, 29, 24
    nv_shr_u32_imm 29, 29, 1
    nv_iadd        11, 28, 29                ; weave = avg(bob, Y_bot)
    nv_bra         .no_deint
.use_bob:
    nv_mov         11, 27
.no_deint:

    ; Load 4 shared UV bytes once for all 8 pixels (r3 = U0|V0|U1|V1)
    nv_ldc32       6,  0,  0x0024            ; uv_stride
    nv_imad        6,  2,  6,  7             ; ry * uv_stride + qx * 4
    nv_ldc64       8,  0,  0x0008            ; uv_va
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      3,  8,  0                 ; r3 = U0|V0|U1|V1

    ; Normalized BT.709 FP32 constants (/255 for FADD.SAT) in r16..r24 (32 GPRs)
    nv_mov32i      16, 0xBD95A025            ; -18.630137 / 255
    nv_mov32i      17, 0x3B95A025            ;  1.16438356 / 255
    nv_mov32i      18, 0x3BE65EE9            ;  1.79274107 / 255
    nv_mov32i      19, 0xBA5B3911            ; -0.21324861 / 255
    nv_mov32i      20, 0xBB08F5B5            ; -0.53290933 / 255
    nv_mov32i      21, 0x3C07B951            ;  2.11240179 / 255
    nv_mov32i      22, 0x437F0000            ;  255.0f
    nv_mov32i      23, 0xFF000000            ;  opaque alpha
    nv_mov32i      24, 0xC3000000            ; -128.0f

    ; Shared Chroma Pair 0 (U0, V0) -> top(r12,r13) + bot(r4,r5)
    nv_lop_and_imm 28, 3,  0xFF
    nv_i2f_s32     28, 28
    nv_fadd        28, 28, 24
    nv_shr_u32_imm 29, 3,  8
    nv_lop_and_imm 29, 29, 0xFF
    nv_i2f_s32     29, 29
    nv_fadd        29, 29, 24
    yuv_pair_chroma
    nv_lop_and_imm 1,  10, 0xFF
    yuv_pix_fast   12
    nv_shr_u32_imm 1,  10, 8
    nv_lop_and_imm 1,  1,  0xFF
    yuv_pix_fast   13
    nv_lop_and_imm 1,  11, 0xFF
    yuv_pix_fast   4
    nv_shr_u32_imm 1,  11, 8
    nv_lop_and_imm 1,  1,  0xFF
    yuv_pix_fast   5

    ; Shared Chroma Pair 1 (U1, V1) -> top(r14,r15) + bot(r6,r7)
    nv_shr_u32_imm 28, 3,  16
    nv_lop_and_imm 28, 28, 0xFF
    nv_i2f_s32     28, 28
    nv_fadd        28, 28, 24
    nv_shr_u32_imm 29, 3,  24
    nv_i2f_s32     29, 29
    nv_fadd        29, 29, 24
    yuv_pair_chroma
    nv_shr_u32_imm 1,  10, 16
    nv_lop_and_imm 1,  1,  0xFF
    yuv_pix_fast   14
    nv_shr_u32_imm 1,  10, 24
    yuv_pix_fast   15
    nv_shr_u32_imm 1,  11, 16
    nv_lop_and_imm 1,  1,  0xFF
    yuv_pix_fast   6
    nv_shr_u32_imm 1,  11, 24
    yuv_pix_fast   7

    ; Two 128-bit coalesced stores: row y0 (r12..r15) & row y0+1 (r4..r7)
    nv_ldc32       28, 0,  0x0028            ; dst_stride
    nv_shl_imm     29, 0,  4                 ; qx * 16
    nv_shl_imm     1,  2,  1                 ; y0 = ry * 2
    nv_imad        30, 1,  28, 29
    nv_ldc64       8,  0,  0x0010            ; dst_va
    nv_iadd_cc     8,  8,  30
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e128     8,  0,  12
    nv_iadd_cc     8,  8,  28
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e128     8,  0,  4
    nv_exit

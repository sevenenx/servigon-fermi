; =============================================================================
; xrgb_to_nv12_sm21.asm - Lossless 32-bit XRGB8888 -> BT.709 NV12 on GF108M
; Processes a 4x2 pixel tile (8 pixels) per thread via 64-bit coalesced loads
; and 32-bit coalesced Y (2x) + UV (1x) stores (GPU video encode pre-proc!).
; CB0: [0x00]=src_va(u64), [0x08]=y_va(u64), [0x10]=uv_va(u64),
;      [0x18]=w(u32), [0x1C]=h(u32), [0x20]=src_stride(u32), [0x24]=y_stride(u32)
; Grid: ((w/4 + 15)/16, (h/2 + 7)/8, 1), Block: (16, 8, 1)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro rgb_to_y rOutY, rPx, rAccR, rAccG, rAccB
    nv_shr_u32_imm 40, rPx, 16
    nv_lop_and_imm 40, 40, 0xFF
    nv_i2f_s32     40, 40                    ; Rf
    nv_shr_u32_imm 41, rPx, 8
    nv_lop_and_imm 41, 41, 0xFF
    nv_i2f_s32     41, 41                    ; Gf
    nv_lop_and_imm 42, rPx, 0xFF
    nv_i2f_s32     42, 42                    ; Bf
    nv_fadd        rAccR, rAccR, 40
    nv_fadd        rAccG, rAccG, 41
    nv_fadd        rAccB, rAccB, 42
    ; BT.709 Y = 16 + 0.182586*R + 0.614231*G + 0.062007*B
    nv_ffma        43, 40, 20, 23
    nv_ffma        43, 41, 21, 43
    nv_ffma        43, 42, 22, 43
    nv_fmax        43, 43, NV_RZ
    nv_fmin        43, 43, 24
    nv_f2i_s32     rOutY, 43
end macro

macro avg_to_uv rOutU, rOutV, rSumR, rSumG, rSumB
    nv_fmul        40, rSumR, 25             ; R_avg = sum / 4
    nv_fmul        41, rSumG, 25
    nv_fmul        42, rSumB, 25
    ; U = 128 - 0.100644*R - 0.338572*G + 0.439216*B
    nv_ffma        43, 40, 26, 29
    nv_ffma        43, 41, 27, 43
    nv_ffma        43, 42, 28, 43
    nv_fmax        43, 43, NV_RZ
    nv_fmin        43, 43, 24
    nv_f2i_s32     rOutU, 43
    ; V = 128 + 0.439216*R - 0.398942*G - 0.040274*B
    nv_ffma        43, 40, 28, 29
    nv_ffma        43, 41, 30, 43
    nv_ffma        43, 42, 31, 43
    nv_fmax        43, 43, NV_RZ
    nv_fmin        43, 43, 24
    nv_f2i_s32     rOutV, 43
end macro

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  4
    nv_iadd        0,  0,  1                 ; r0 = qx
    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  3
    nv_iadd        2,  2,  3                 ; r2 = by (pair row = y / 2)

    nv_ldc32       4,  0,  0x0018            ; w
    nv_shr_u32_imm 4,  4,  2
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 4
    nv_exit_p      0,  0
    nv_ldc32       5,  0,  0x001C            ; h
    nv_shr_u32_imm 5,  5,  1
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 5
    nv_exit_p      0,  0

    ; Load BT.709 RGB->YUV FP32 constants
    nv_mov32i      20, 0x3E3AF9DB            ;  0.182586f
    nv_mov32i      21, 0x3F1D3E93            ;  0.614231f
    nv_mov32i      22, 0x3D7DFE34            ;  0.062007f
    nv_mov32i      23, 0x41800000            ;  16.0f
    nv_mov32i      24, 0x437F0000            ;  255.0f
    nv_mov32i      25, 0x3E800000            ;  0.25f
    nv_mov32i      26, 0xBDCE2328            ; -0.100644f
    nv_mov32i      27, 0xBEAD5979            ; -0.338572f
    nv_mov32i      28, 0x3EE0E0E1            ;  0.439216f
    nv_mov32i      29, 0x43000000            ;  128.0f
    nv_mov32i      30, 0xBECC41C8            ; -0.398942f
    nv_mov32i      31, 0xBD24F3A5            ; -0.040274f

    ; Source addr for row 2*by and row 2*by+1
    nv_shl_imm     3,  2,  1                 ; y0 = 2*by
    nv_ldc32       6,  0,  0x0020            ; src_stride
    nv_shl_imm     7,  0,  4                 ; qx * 16
    nv_imad        4,  3,  6,  7             ; off_row0
    nv_ldc64       8,  0,  0x0000            ; src_va
    nv_iadd_cc     8,  8,  4
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e64      12, 8,  0                 ; r12=p00, r13=p01
    nv_ld_e64      14, 8,  8                 ; r14=p02, r15=p03
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e64      16, 8,  0                 ; r16=p10, r17=p11
    nv_ld_e64      18, 8,  8                 ; r18=p12, r19=p13

    ; Zero RGB accumulators: left=(r32,r33,r34), right=(r35,r36,r37)
    nv_mov         32, NV_RZ
    nv_mov         33, NV_RZ
    nv_mov         34, NV_RZ
    nv_mov         35, NV_RZ
    nv_mov         36, NV_RZ
    nv_mov         37, NV_RZ

    ; Row 0 Y pack -> r48
    rgb_to_y       48, 12, 32, 33, 34
    rgb_to_y       49, 13, 32, 33, 34
    nv_shl_imm     49, 49, 8
    nv_lop_or      48, 48, 49
    rgb_to_y       49, 14, 35, 36, 37
    nv_shl_imm     49, 49, 16
    nv_lop_or      48, 48, 49
    rgb_to_y       49, 15, 35, 36, 37
    nv_shl_imm     49, 49, 24
    nv_lop_or      48, 48, 49

    ; Row 1 Y pack -> r50
    rgb_to_y       50, 16, 32, 33, 34
    rgb_to_y       49, 17, 32, 33, 34
    nv_shl_imm     49, 49, 8
    nv_lop_or      50, 50, 49
    rgb_to_y       49, 18, 35, 36, 37
    nv_shl_imm     49, 49, 16
    nv_lop_or      50, 50, 49
    rgb_to_y       49, 19, 35, 36, 37
    nv_shl_imm     49, 49, 24
    nv_lop_or      50, 50, 49

    ; Store Y row0 and row1
    nv_ldc32       6,  0,  0x0024            ; y_stride
    nv_shl_imm     7,  0,  2                 ; qx * 4
    nv_imad        4,  3,  6,  7             ; y0 * y_stride + qx*4
    nv_ldc64       8,  0,  0x0008            ; y_va
    nv_iadd_cc     8,  8,  4
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e32      8,  0,  48
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e32      8,  0,  50

    ; Compute U0,V0,U1,V1 -> pack into r51 -> store to uv_va + by*y_stride + qx*4
    avg_to_uv      51, 52, 32, 33, 34
    nv_shl_imm     52, 52, 8
    nv_lop_or      51, 51, 52
    avg_to_uv      52, 53, 35, 36, 37
    nv_shl_imm     52, 52, 16
    nv_lop_or      51, 51, 52
    nv_shl_imm     53, 53, 24
    nv_lop_or      51, 51, 53

    nv_imad        4,  2,  6,  7             ; by * y_stride + qx*4
    nv_ldc64       8,  0,  0x0010            ; uv_va
    nv_iadd_cc     8,  8,  4
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e32      8,  0,  51
    nv_exit

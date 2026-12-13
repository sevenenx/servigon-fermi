; =============================================================================
; nv12_to_xrgb8888_sm21.asm - BT.709 NV12 -> Lossless 32-bit XRGB8888 on GF108M
; Processes 4 horizontally adjacent pixels per thread via 32-bit coalesced Y/UV
; loads and two 64-bit coalesced ST.E bursts straight into VRAM or PCIe GTT!
; CB0: [0x00]=y_va(u64), [0x08]=uv_va(u64), [0x10]=dst_va(u64),
;      [0x18]=w(u32), [0x1C]=h(u32), [0x20]=y_stride(u32), [0x24]=uv_stride(u32),
;      [0x28]=dst_stride(u32) (bytes)
; Grid: ((w/4 + 15)/16, (h + 7)/8, 1), Block: (16, 8, 1)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro yuv_pix rOut, rYint, rUc, rVc
    nv_i2f_s32     40, rYint
    nv_fadd        40, 40, 20                ; Y - 16.0
    nv_fmul        40, 40, 21                ; Yf = (Y - 16) * 1.16438356
    ; R = clamp(Yf + 1.792741 * Vc, 0, 255)
    nv_ffma        41, 22, rVc, 40
    nv_fmax        41, 41, NV_RZ
    nv_fmin        41, 41, 26
    nv_f2i_s32     44, 41
    ; G = clamp(Yf - 0.213249 * Uc - 0.532909 * Vc, 0, 255)
    nv_ffma        42, 23, rUc, 40
    nv_ffma        42, 24, rVc, 42
    nv_fmax        42, 42, NV_RZ
    nv_fmin        42, 42, 26
    nv_f2i_s32     45, 42
    ; B = clamp(Yf + 2.112402 * Uc, 0, 255)
    nv_ffma        43, 25, rUc, 40
    nv_fmax        43, 43, NV_RZ
    nv_fmin        43, 43, 26
    nv_f2i_s32     46, 43
    ; Pack 0xFFRRGGBB
    nv_shl_imm     44, 44, 16
    nv_shl_imm     45, 45, 8
    nv_lop_or      rOut, 44, 45
    nv_lop_or      rOut, rOut, 46
    nv_lop_or      rOut, rOut, 27
end macro

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  4
    nv_iadd        0,  0,  1                 ; r0 = qx (quad x = x / 4)
    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  3
    nv_iadd        2,  2,  3                 ; r2 = y

    nv_ldc32       4,  0,  0x0018            ; r4 = w
    nv_shr_u32_imm 4,  4,  2                 ; r4 = w / 4
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 4
    nv_exit_p      0,  0
    nv_ldc32       5,  0,  0x001C            ; r5 = h
    nv_isetp_u32   NV_CMP_GE, 0, 7, 2, 5
    nv_exit_p      0,  0

    ; Load 4 Y bytes at y_va + y * y_stride + qx * 4
    nv_ldc32       6,  0,  0x0020            ; y_stride
    nv_shl_imm     7,  0,  2                 ; qx * 4
    nv_imad        6,  2,  6,  7             ; y_off
    nv_ldc64       8,  0,  0x0000            ; y_va
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      10, 8,  0                 ; r10 = Y0|Y1|Y2|Y3

    ; Load 4 UV bytes (U0,V0,U1,V1) at uv_va + (y >> 1) * uv_stride + qx * 4
    nv_shr_u32_imm 3,  2,  1                 ; y >> 1
    nv_ldc32       6,  0,  0x0024            ; uv_stride
    nv_imad        6,  3,  6,  7             ; uv_off
    nv_ldc64       8,  0,  0x0008            ; uv_va
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_ld_e32      11, 8,  0                 ; r11 = U0|V0|U1|V1

    ; BT.709 FP32 constants
    nv_mov32i      20, 0xC1800000            ; -16.0f
    nv_mov32i      21, 0x3F950B0F            ;  1.16438356f
    nv_mov32i      22, 0x3FE5789A            ;  1.79274107f (cRV)
    nv_mov32i      23, 0xBE5A5E35            ; -0.21324861f (cGU)
    nv_mov32i      24, 0xBF086C5F            ; -0.53290933f (cGV)
    nv_mov32i      25, 0x40073187            ;  2.11240179f (cBU)
    nv_mov32i      26, 0x437F0000            ;  255.0f
    nv_mov32i      27, 0xFF000000            ;  opaque alpha
    nv_mov32i      28, 0xC3000000            ; -128.0f

    ; Unpack U0, V0 -> r30, r31 (float - 128)
    nv_lop_and_imm 30, 11, 0xFF
    nv_i2f_s32     30, 30
    nv_fadd        30, 30, 28
    nv_shr_u32_imm 31, 11, 8
    nv_lop_and_imm 31, 31, 0xFF
    nv_i2f_s32     31, 31
    nv_fadd        31, 31, 28

    ; Pixels 0 & 1 -> r12, r13
    nv_lop_and_imm 34, 10, 0xFF
    yuv_pix        12, 34, 30, 31
    nv_shr_u32_imm 34, 10, 8
    nv_lop_and_imm 34, 34, 0xFF
    yuv_pix        13, 34, 30, 31

    ; Unpack U1, V1 -> r32, r33
    nv_shr_u32_imm 32, 11, 16
    nv_lop_and_imm 32, 32, 0xFF
    nv_i2f_s32     32, 32
    nv_fadd        32, 32, 28
    nv_shr_u32_imm 33, 11, 24
    nv_i2f_s32     33, 33
    nv_fadd        33, 33, 28

    ; Pixels 2 & 3 -> r14, r15
    nv_shr_u32_imm 34, 10, 16
    nv_lop_and_imm 34, 34, 0xFF
    yuv_pix        14, 34, 32, 33
    nv_shr_u32_imm 34, 10, 24
    yuv_pix        15, 34, 32, 33

    ; Store 4 XRGB8888 pixels via two 64-bit coalesced bursts at dst_va + y*dst_stride + qx*16
    nv_ldc32       6,  0,  0x0028            ; dst_stride
    nv_shl_imm     7,  0,  4                 ; qx * 16
    nv_imad        6,  2,  6,  7             ; dst_off
    nv_ldc64       8,  0,  0x0010            ; dst_va
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  NV_RZ
    nv_st_e64      8,  0,  12
    nv_st_e64      8,  8,  14
    nv_exit

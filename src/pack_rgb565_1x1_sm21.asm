; =============================================================================
; pack_rgb565_1x1_sm21.asm - Full-Resolution 1:1 RGBA8 -> RGB565 GPU Packer
; Cuts PCIe BAR1 WC readback bandwidth in HALF (2x faster live windows!) with
; ZERO downscaling! Works on any window size (even pixel count).
; CB0: [0x00]=src_va(u64), [0x08]=dst_va(u64), [0x10]=n_pairs(u32) = (w*h)/2
; Grid: ((n_pairs+255)/256, 1, 1), Block: (256, 1, 1) -> 2 pixels/thread
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  8
    nv_iadd        0,  0,  1                 ; r0 = pair_idx
    nv_ldc32       12, 0,  0x0010            ; r12 = n_pairs
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 12
    nv_exit_p      0,  0

    ; src = src_va + pair_idx * 8
    nv_shl_imm     2,  0,  3
    nv_ldc64       4,  0,  0x0000
    nv_iadd_cc     4,  4,  2
    nv_iadd_x      5,  5,  NV_RZ
    nv_ld_e64      8,  4,  0                 ; r8 = pixel0, r9 = pixel1

    ; dst = dst_va + pair_idx * 4
    nv_shl_imm     3,  0,  2
    nv_ldc64       6,  0,  0x0008
    nv_iadd_cc     6,  6,  3
    nv_iadd_x      7,  7,  NV_RZ

    ; Pack pixel 0 (r8 = 0xAABBGGRR) -> r16 = RGB565
    nv_lop_and_imm 16, 8,  0xF8
    nv_shl_imm     16, 16, 8
    nv_shr_u32_imm 17, 8,  5
    nv_lop_and_imm 17, 17, 0x07E0
    nv_lop_or      16, 16, 17
    nv_shr_u32_imm 18, 8,  19
    nv_lop_and_imm 18, 18, 0x001F
    nv_lop_or      16, 16, 18

    ; Pack pixel 1 (r9 = 0xAABBGGRR) -> r19 = RGB565
    nv_lop_and_imm 19, 9,  0xF8
    nv_shl_imm     19, 19, 8
    nv_shr_u32_imm 17, 9,  5
    nv_lop_and_imm 17, 17, 0x07E0
    nv_lop_or      19, 19, 17
    nv_shr_u32_imm 18, 9,  19
    nv_lop_and_imm 18, 18, 0x001F
    nv_lop_or      19, 19, 18

    nv_shl_imm     19, 19, 16
    nv_lop_or      16, 16, 19
    nv_st_e32      6,  0,  16
    nv_exit

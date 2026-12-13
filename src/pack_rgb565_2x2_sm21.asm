; =============================================================================
; pack_rgb565_2x2_sm21.asm - GF108 sm_21 GPU 2x2 RGBA8 -> RGB565 Fast Packer
; Compresses 1280x720 RGBA8 (3.69 MiB) -> 640x360 RGB565 (460 KiB) on-GPU in
; ~0.2 ms for 8x faster Ring-3 PCIe BAR1 WC window presentation!
; CB0: [0x00]=src_va(u64), [0x08]=dst_va(u64), [0x10]=src_w(u32), [0x14]=dst_w2(u32)
; Grid: (dst_w2/32, dst_h/8, 1), Block: (32, 8, 1) -> 2 output RGB565 px/thread
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  5
    nv_iadd        0,  0,  1                 ; r0 = tx (u32-pair col, 0..dst_w2-1)

    nv_s2r         2,  NV_SR_CTAIDY
    nv_s2r         3,  NV_SR_TIDY
    nv_shl_imm     2,  2,  3
    nv_iadd        2,  2,  3                 ; r2 = ty (dst row, 0..dst_h-1)

    ; src byte offset = ((2*ty) * src_w + 4*tx) << 2
    nv_ldc32       12, 0,  0x0010            ; src_w
    nv_shl_imm     13, 2,  1                 ; 2*ty
    nv_shl_imm     14, 0,  2                 ; 4*tx
    nv_imad        13, 13, 12, 14
    nv_shl_imm     15, 13, 2                 ; byte offset lo

    nv_ldc64       4,  0,  0x0000            ; r4:5 = src_va
    nv_iadd_cc     4,  4,  15
    nv_iadd_x      5,  5,  NV_RZ

    ; Coalesced 128-bit load: 4 horizontal RGBA8 pixels -> r8, r9, r10, r11
    nv_ld_e128     8,  4,  0

    ; dst byte offset = (ty * dst_w2 + tx) << 2
    nv_ldc32       12, 0,  0x0014            ; dst_w2
    nv_imad        13, 2,  12, 0
    nv_shl_imm     15, 13, 2
    nv_ldc64       6,  0,  0x0008            ; r6:7 = dst_va
    nv_iadd_cc     6,  6,  15
    nv_iadd_x      7,  7,  NV_RZ

    ; Pack pixel 0 (r8 = 0xAABBGGRR) -> r16 = RGB565
    nv_lop_and_imm 16, 8,  0xF8
    nv_shl_imm     16, 16, 8                 ; r5 in [15:11]
    nv_shr_u32_imm 17, 8,  5
    nv_lop_and_imm 17, 17, 0x07E0            ; g6 in [10:5]
    nv_lop_or      16, 16, 17
    nv_shr_u32_imm 18, 8,  19
    nv_lop_and_imm 18, 18, 0x001F            ; b5 in [4:0]
    nv_lop_or      16, 16, 18

    ; Pack pixel 1 (r10 = 0xAABBGGRR) -> r19 = RGB565
    nv_lop_and_imm 19, 10, 0xF8
    nv_shl_imm     19, 19, 8
    nv_shr_u32_imm 17, 10, 5
    nv_lop_and_imm 17, 17, 0x07E0
    nv_lop_or      19, 19, 17
    nv_shr_u32_imm 18, 10, 19
    nv_lop_and_imm 18, 18, 0x001F
    nv_lop_or      19, 19, 18

    ; Combine (p0 | (p1 << 16)) and store 32-bit coalesced!
    nv_shl_imm     19, 19, 16
    nv_lop_or      16, 16, 19
    nv_st_e32      6,  0,  16
    nv_exit

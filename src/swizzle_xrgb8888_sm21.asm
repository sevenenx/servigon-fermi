; =============================================================================
; swizzle_xrgb8888_sm21.asm - Lossless 32-bit RGBA8 -> XRGB8888 PCIe Turbo Copy
; Reads 2 RGBA8 pixels (8 B) from VRAM and writes 2 lossless 32-bit XRGB8888
; pixels (8 B) directly into PCIe GTT (GF100_TARGET_SYS_SNOOP) via coalesced
; 64-bit ST.E bursts (256 B/warp = optimal PCIe 2.0 Posted Write burst!).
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

    ; Byte offset = pair_idx * 8 (64-bit coalesced load & store)
    nv_shl_imm     2,  0,  3
    nv_ldc64       4,  0,  0x0000            ; src_va
    nv_iadd_cc     4,  4,  2
    nv_iadd_x      5,  5,  NV_RZ
    nv_ld_e64      8,  4,  0                 ; r8 = pix0, r9 = pix1

    nv_ldc64       6,  0,  0x0008            ; dst_va (GTT or VRAM)
    nv_iadd_cc     6,  6,  2
    nv_iadd_x      7,  7,  NV_RZ

    nv_mov32i      20, 0xFF000000            ; opaque alpha for XRGB8888

    ; Pixel 0: 0xAABBGGRR -> 0xFFRRGGBB
    nv_lop_and_imm 16, 8,  0x00FF
    nv_shl_imm     16, 16, 16                ; R << 16
    nv_lop_and_imm 18, 8,  0xFF00            ; G << 8
    nv_lop_or      16, 16, 18
    nv_shr_u32_imm 18, 8,  16
    nv_lop_and_imm 18, 18, 0x00FF            ; B
    nv_lop_or      16, 16, 18
    nv_lop_or      16, 16, 20                ; | 0xFF000000

    ; Pixel 1: 0xAABBGGRR -> 0xFFRRGGBB
    nv_lop_and_imm 17, 9,  0x00FF
    nv_shl_imm     17, 17, 16
    nv_lop_and_imm 18, 9,  0xFF00
    nv_lop_or      17, 17, 18
    nv_shr_u32_imm 18, 9,  16
    nv_lop_and_imm 18, 18, 0x00FF
    nv_lop_or      17, 17, 18
    nv_lop_or      17, 17, 20

    nv_st_e64      6,  0,  16                ; 8B coalesced store (r16, r17)
    nv_membar_sys
    nv_exit

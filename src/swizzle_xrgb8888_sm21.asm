; =============================================================================
; swizzle_xrgb8888_sm21.asm - Turbo 128-bit RGBA8 -> XRGB8888 PCIe DMA Kernel
; Reads 4 RGBA8 pixels (16 B) via LD.E.128 and writes 4 XRGB8888 pixels (16 B)
; directly into PCIe GTT via ST.E.128 (512 B/warp posted write bursts!).
; CB0: [0x00]=src_va(u64), [0x08]=dst_va(u64), [0x10]=n_quads(u32) = (w*h)/4
; Grid: ((n_quads+255)/256, 1, 1), Block: (256, 1, 1) -> 4 pixels/thread
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro swiz_px rD, rS
    nv_lop_and_imm rD, rS, 0x00FF
    nv_shl_imm     rD, rD, 16                ; R << 16
    nv_lop_and_imm 22, rS, 0xFF00            ; G << 8
    nv_lop_or      rD, rD, 22
    nv_shr_u32_imm 22, rS, 16
    nv_lop_and_imm 22, 22, 0x00FF            ; B
    nv_lop_or      rD, rD, 22
    nv_lop_or      rD, rD, 20                ; | 0xFF000000
end macro

    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_TIDX
    nv_shl_imm     0,  0,  8
    nv_iadd        0,  0,  1                 ; r0 = quad_idx
    nv_ldc32       12, 0,  0x0010            ; r12 = n_quads
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 12
    nv_exit_p      0,  0

    ; Byte offset = quad_idx * 16 (128-bit coalesced load & store)
    nv_shl_imm     2,  0,  4
    nv_ldc64       4,  0,  0x0000            ; src_va
    nv_iadd_cc     4,  4,  2
    nv_iadd_x      5,  5,  NV_RZ
    nv_ld_e128     8,  4,  0                 ; r8..r11 = 4 RGBA8 pixels

    nv_ldc64       6,  0,  0x0008            ; dst_va (PCIe GTT)
    nv_iadd_cc     6,  6,  2
    nv_iadd_x      7,  7,  NV_RZ

    nv_mov32i      20, 0xFF000000
    swiz_px        16, 8
    swiz_px        17, 9
    swiz_px        18, 10
    swiz_px        19, 11

    nv_st_e128     6,  0,  16                ; 16B coalesced store (r16..r19)
    nv_exit

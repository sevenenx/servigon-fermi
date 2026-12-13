; =============================================================================
; sgemm8x4_v3_sm21.inc - True Double-Buffered Overlapped 128x64x8 FP32 SGEMM
;   Combines v1's 189-GFLOPS reg-double-buffered inner loop (a0<->a1, b0<->b1)
;   with async DDR3 prefetch (4xLD.E.32 A + 1xLD.E.64 B -> r44..47, r52..53)
;   overlapped behind all 256 FFMAs + 2x8K double-buffered smem (2 blks/SM!)
;   GPR=63 (0 spills!), Shared=16384B, 1 BAR.SYNC/tile, 0 bank conflicts!
; =============================================================================

include 'sgemm8x4_v3_kstep.inc'

macro emit_sgemm8x4_v3_sm21
    local tile_lp, tile_done
    rept 32 i:0
        nv_mov32i i, 0
    end rept
    nv_s2r         32, NV_SR_TIDX
    nv_s2r         33, NV_SR_TIDY
    nv_shl_imm     34, 33, 4
    nv_iadd        34, 34, 32                ; r34 = tid (0..255)
    nv_ldc32       35, 0, 0x0018             ; r35 = N

    ; LDS offsets (buf 0): wx=tid&7, wy=tid>>3
    nv_lop_and_imm 57, 34, 7
    nv_shr_u32_imm 56, 34, 3
    nv_shl_imm     56, 56, 4                 ; r56 = s_as_ld = wy*16
    nv_shl_imm     57, 57, 4
    nv_iadd_imm    57, 57, 0x1080            ; r57 = s_bs_ld = 0x1080 + wx*16

    ; STS offsets (buf 0): A (a_col=tid&7, a_row=tid>>3), B (b_k=tid>>5, b_col2=tid&31)
    nv_lop_and_imm 36, 34, 7                 ; a_col (0..7)
    nv_shr_u32_imm 37, 34, 3                 ; a_row (0..31)
    nv_mov32i      38, 528
    nv_shl_imm     39, 37, 2
    nv_imad        60, 36, 38, 39            ; r60 = s_as_st = a_col*528 + a_row*4
    nv_shr_u32_imm 38, 34, 5                 ; b_k (0..7)
    nv_lop_and_imm 39, 34, 31                ; b_col2 (0..31)
    nv_shl_imm     61, 38, 8                 ; b_k * 256
    nv_shl_imm     40, 39, 3                 ; b_col2 * 8
    nv_iadd        61, 61, 40
    nv_iadd_imm    61, 61, 0x1080            ; r61 = s_bs_st

    ; r54:55 = &A[cta_row + a_row, a_col]
    nv_s2r         40, NV_SR_CTAIDY
    nv_shl_imm     40, 40, 7
    nv_iadd        40, 40, 37
    nv_imad        40, 40, 35, 36
    nv_shl_imm     41, 40, 2
    nv_shr_u32_imm 42, 40, 30
    nv_ldc64       54, 0, 0x0000
    nv_iadd_cc     54, 54, 41
    nv_iadd_x      55, 55, 42

    ; r58:59 = &B[b_k, cta_col + b_col2*2]
    nv_s2r         40, NV_SR_CTAIDX
    nv_shl_imm     40, 40, 6
    nv_shl_imm     39, 39, 1
    nv_iadd        40, 40, 39
    nv_imad        40, 38, 35, 40
    nv_shl_imm     41, 40, 2
    nv_shr_u32_imm 42, 40, 30
    nv_ldc64       58, 0, 0x0008
    nv_iadd_cc     58, 58, 41
    nv_iadd_x      59, 59, 42

    ; Prologue: load Tile 0 into buf 0, advance pointers by K=8, set s_st -> buf 1
    nv_shl_imm     32, 35, 7                 ; 32 * N * 4B
    nv_mov         34, 54
    nv_mov         35, 55
    nv_ld_e64      52, 58, 0
    nv_ld_e32      44, 34, 0
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32      45, 34, 0
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32      46, 34, 0
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32      47, 34, 0
    nv_mov32i      36, 32                    ; A_stride = 8 * 4B
    nv_ldc32       37, 0, 0x0018
    nv_shl_imm     37, 37, 5                 ; B_stride = 8 * N * 4B
    nv_iadd_cc     54, 54, 36
    nv_iadd_x      55, 55, NV_RZ
    nv_iadd_cc     58, 58, 37
    nv_iadd_x      59, 59, NV_RZ
    nv_sts32       60, 0,   44
    nv_sts32       60, 128, 45
    nv_sts32       60, 256, 46
    nv_sts32       60, 384, 47
    nv_sts64       61, 0,   52
    nv_lop_xor_imm 60, 60, 0x2000
    nv_lop_xor_imm 61, 61, 0x2000
    nv_mov32i      62, 8
    nv_bar_sync    0

tile_lp:
    nv_ldc32       32, 0, 0x0018
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 62, 32
    nv_ld_e64_p    NV_P0, 0, 52, 58, 0       ; async prefetch B (in flight!)
    nv_shl_imm     32, 32, 7                 ; 32 * N * 4B
    nv_mov         34, 54
    nv_mov         35, 55
    nv_ld_e32_p    NV_P0, 0, 44, 34, 0       ; async prefetch A0..A3 (in flight!)
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 45, 34, 0
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 46, 34, 0
    nv_iadd_cc     34, 34, 32
    nv_iadd_x      35, 35, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 47, 34, 0

    nv_lds128      32, 56, 0
    nv_lds128      36, 57, 0
    rept 4 p:0
        emit_sgv3_kstep (p * 2),     32, 48
        emit_sgv3_kstep (p * 2 + 1), 48, 32
    end rept

    nv_bra_p       NV_P0, 1, tile_done
    nv_sts32       60, 0,   44
    nv_sts32       60, 128, 45
    nv_sts32       60, 256, 46
    nv_sts32       60, 384, 47
    nv_sts64       61, 0,   52
    nv_lop_xor_imm 56, 56, 0x2000
    nv_lop_xor_imm 57, 57, 0x2000
    nv_lop_xor_imm 60, 60, 0x2000
    nv_lop_xor_imm 61, 61, 0x2000
    nv_mov32i      36, 32
    nv_ldc32       37, 0, 0x0018
    nv_shl_imm     37, 37, 5
    nv_iadd_cc     54, 54, 36
    nv_iadd_x      55, 55, NV_RZ
    nv_iadd_cc     58, 58, 37
    nv_iadd_x      59, 59, NV_RZ
    nv_iadd_imm    62, 62, 8
    nv_bar_sync    0
    nv_bra         tile_lp

tile_done:
    nv_s2r         32, NV_SR_TIDX
    nv_s2r         33, NV_SR_TIDY
    nv_shl_imm     34, 33, 4
    nv_iadd        34, 34, 32
    nv_lop_and_imm 32, 34, 7
    nv_shr_u32_imm 33, 34, 3
    nv_s2r         36, NV_SR_CTAIDY
    nv_shl_imm     36, 36, 7
    nv_shl_imm     33, 33, 2
    nv_iadd        36, 36, 33
    nv_s2r         37, NV_SR_CTAIDX
    nv_shl_imm     37, 37, 6
    nv_shl_imm     32, 32, 2
    nv_iadd        37, 37, 32
    nv_ldc32       35, 0, 0x0018
    nv_imad        38, 36, 35, 37
    nv_shl_imm     40, 38, 2
    nv_shr_u32_imm 41, 38, 30
    nv_ldc64       54, 0, 0x0010
    nv_iadd_cc     54, 54, 40
    nv_iadd_x      55, 55, 41
    nv_shl_imm     39, 35, 2
    emit_sgv3_store_row 3, 2, 1, 6, 19, 18, 17, 22
    nv_iadd_cc     54, 54, 39
    nv_iadd_x      55, 55, NV_RZ
    emit_sgv3_store_row 10, 7, 0, 4, 26, 23, 16, 20
    nv_iadd_cc     54, 54, 39
    nv_iadd_x      55, 55, NV_RZ
    emit_sgv3_store_row 5, 11, 8, 9, 21, 27, 24, 25
    nv_iadd_cc     54, 54, 39
    nv_iadd_x      55, 55, NV_RZ
    emit_sgv3_store_row 14, 12, 15, 13, 30, 28, 31, 29
    nv_membar_gl
    nv_exit
end macro

; =============================================================================
; sgemm4x4_v2_sm21.inc - Coalesced Double-Buffered LDS.128 FP32 SGEMM (sm_21)
;   Block=(16,16,1)=256T, Grid=(N/64,N/64,1), Shared=16896B (2x 0x2100B), GPR=63
;   100% coalesced A (4x LD.E.32 along tx) + B (1x LD.E.128), LDS.128 (4x fewer
;   shared loads), double-buffered regs+shmem, 1 BAR.SYNC/tile, 4x ST.E.128!
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32, multiple of 64)
; =============================================================================
macro emit_sg4v2_kstep k, ca, cb, na, nb
    nv_ffma 0,  (ca + 0), (cb + 0), 0
    nv_ffma 5,  (ca + 1), (cb + 1), 5
    nv_ffma 10, (ca + 2), (cb + 2), 10
    nv_ffma 15, (ca + 3), (cb + 3), 15
    if k < 15
        nv_lds128 na, 59, ((k + 1) * 272)
    end if
    nv_ffma 1,  (ca + 0), (cb + 1), 1
    nv_ffma 6,  (ca + 1), (cb + 2), 6
    nv_ffma 11, (ca + 2), (cb + 3), 11
    nv_ffma 12, (ca + 3), (cb + 0), 12
    if k < 15
        nv_lds128 nb, 60, ((k + 1) * 256)
    end if
    nv_ffma 2,  (ca + 0), (cb + 2), 2
    nv_ffma 7,  (ca + 1), (cb + 3), 7
    nv_ffma 8,  (ca + 2), (cb + 0), 8
    nv_ffma 13, (ca + 3), (cb + 1), 13
    nv_ffma 3,  (ca + 0), (cb + 3), 3
    nv_ffma 4,  (ca + 1), (cb + 0), 4
    nv_ffma 9,  (ca + 2), (cb + 1), 9
    nv_ffma 14, (ca + 3), (cb + 2), 14
end macro

macro emit_sg4v2_load_a pred
    nv_mov         58, 34
    nv_mov         59, 35
    nv_ld_e32_p    pred, 0, 40, 58, 0
    nv_iadd_cc     58, 58, 38
    nv_iadd_x      59, 59, NV_RZ
    nv_ld_e32_p    pred, 0, 41, 58, 0
    nv_iadd_cc     58, 58, 38
    nv_iadd_x      59, 59, NV_RZ
    nv_ld_e32_p    pred, 0, 42, 58, 0
    nv_iadd_cc     58, 58, 38
    nv_iadd_x      59, 59, NV_RZ
    nv_ld_e32_p    pred, 0, 43, 58, 0
end macro

macro emit_sgemm4x4_v2_sm21
    local tile_lp, tile_done
    rept 16 i:0
        nv_mov32i i, 0
    end rept
    nv_s2r         24, NV_SR_TIDX            ; r24 = tx (0..15)
    nv_s2r         25, NV_SR_TIDY            ; r25 = ty (0..15)
    nv_ldc32       26, 0, 0x0018             ; r26 = N
    nv_s2r         27, NV_SR_CTAIDY
    nv_shl_imm     27, 27, 6                 ; r27 = cta_row = ctaid.y * 64
    nv_s2r         28, NV_SR_CTAIDX
    nv_shl_imm     28, 28, 6                 ; r28 = cta_col = ctaid.x * 64

    ; Shared offsets: As[k][row] stride=272B, Bs[k][col] base=0x1100 stride=256B
    nv_mov32i      56, 272
    nv_shl_imm     33, 25, 2                 ; ty * 4
    nv_imad        29, 24, 56, 33            ; r29 = s_as_st = tx*272 + ty*4
    nv_shl_imm     31, 25, 4                 ; r31 = s_as_ld = ty * 16 (16B aligned)
    nv_shl_imm     32, 24, 4                 ; tx * 16
    nv_shl_imm     56, 25, 8                 ; ty * 256
    nv_iadd        30, 56, 32
    nv_iadd_imm    30, 30, 0x1100            ; r30 = s_bs_st = 0x1100 + ty*256 + tx*16
    nv_iadd_imm    32, 32, 0x1100            ; r32 = s_bs_ld = 0x1100 + tx*16

    ; r34:r35 = &A[cta_row + ty, tx] (100% coalesced along tx!)
    nv_iadd        58, 27, 25
    nv_imad        58, 58, 26, 24
    nv_shl_imm     59, 58, 2
    nv_shr_u32_imm 60, 58, 30
    nv_ldc64       34, 0, 0x0000
    nv_iadd_cc     34, 34, 59
    nv_iadd_x      35, 35, 60

    ; r36:r37 = &B[ty, cta_col + tx*4] (100% coalesced 16B LD.E.128!)
    nv_shl_imm     58, 24, 2
    nv_iadd        58, 28, 58
    nv_imad        58, 25, 26, 58
    nv_shl_imm     59, 58, 2
    nv_shr_u32_imm 60, 58, 30
    nv_ldc64       36, 0, 0x0008
    nv_iadd_cc     36, 36, 59
    nv_iadd_x      37, 37, 60

    nv_shl_imm     38, 26, 6                 ; r38 = stride16 = 16 * N * 4
    nv_mov32i      56, 64                    ; r56 = 64 (16 floats step for A)
    nv_mov32i      57, 0                     ; r57 = cur_buf (0 or 0x2100)
    nv_mov32i      39, 16                    ; r39 = next k_base

    ; Prologue: load Tile 0 into Buffer 0
    emit_sg4v2_load_a NV_PT
    nv_ld_e128     44, 36, 0
    nv_iadd_cc     34, 34, 56
    nv_iadd_x      35, 35, NV_RZ
    nv_iadd_cc     36, 36, 38
    nv_iadd_x      37, 37, NV_RZ
    rept 4 m:0
        nv_sts32   29, (m * 64), (40 + m)
    end rept
    nv_sts128      30, 0, 44
    nv_bar_sync    0

tile_lp:
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 39, 26
    emit_sg4v2_load_a NV_P0
    nv_ld_e128_p   NV_P0, 0, 44, 36, 0

    nv_iadd        59, 57, 31
    nv_iadd        60, 57, 32
    nv_lds128      16, 59, 0
    nv_lds128      20, 60, 0

    rept 8 p:0
        emit_sg4v2_kstep (p * 2),     16, 20, 48, 52
        emit_sg4v2_kstep (p * 2 + 1), 48, 52, 16, 20
    end rept

    nv_bra_p       NV_P0, 1, tile_done
    nv_lop_xor_imm 57, 57, 0x2100
    nv_iadd_cc     34, 34, 56
    nv_iadd_x      35, 35, NV_RZ
    nv_iadd_cc     36, 36, 38
    nv_iadd_x      37, 37, NV_RZ
    nv_iadd_imm    39, 39, 16
    nv_iadd        59, 57, 29
    nv_iadd        60, 57, 30
    rept 4 m:0
        nv_sts32   59, (m * 64), (40 + m)
    end rept
    nv_sts128      60, 0, 44
    nv_bar_sync    0
    nv_bra         tile_lp

tile_done:
    nv_shl_imm     58, 25, 2
    nv_iadd        58, 27, 58
    nv_shl_imm     59, 24, 2
    nv_iadd        59, 28, 59
    nv_imad        58, 58, 26, 59
    nv_shl_imm     59, 58, 2
    nv_shr_u32_imm 60, 58, 30
    nv_ldc64       42, 0, 0x0010
    nv_iadd_cc     42, 42, 59
    nv_iadd_x      43, 43, 60
    nv_shl_imm     38, 26, 2
    rept 4 m:0
        nv_st_e128 42, 0, (m * 4)
        if m < 3
            nv_iadd_cc 42, 42, 38
            nv_iadd_x  43, 43, NV_RZ
        end if
    end rept
    nv_membar_gl
    nv_exit
end macro

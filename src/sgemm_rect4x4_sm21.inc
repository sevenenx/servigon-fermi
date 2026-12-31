; sgemm_rect4x4_sm21.inc - 4x4 Register-Tiled Rectangular LDS.128 SGEMM (sm_21)
; r0..r15=C[4][4], r16..r23/r48..r55=A/B, r24..r43=dims/addrs/k0, r56..r62=tmp
macro emit_r4_kstep k, ca, cb, na, nb
    nv_ffma 0,  (ca + 0), (cb + 0), 0
    nv_ffma 5,  (ca + 1), (cb + 1), 5
    nv_ffma 10, (ca + 2), (cb + 2), 10
    nv_ffma 15, (ca + 3), (cb + 3), 15
    if k < 15
        nv_lds128 na, 33, ((k + 1) * 272)
    end if
    nv_ffma 1,  (ca + 0), (cb + 1), 1
    nv_ffma 6,  (ca + 1), (cb + 2), 6
    nv_ffma 11, (ca + 2), (cb + 3), 11
    nv_ffma 12, (ca + 3), (cb + 0), 12
    if k < 15
        nv_lds128 nb, 35, ((k + 1) * 256)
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

macro emit_r4_load_a_one m
    local a_norm_ok
    nv_iadd_imm    56, 44, (m * 16)          ; r56 = row_a = cta_row + ty + m*16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 56, 26
    nv_mov32i      60, 0
    nv_mov32i_p    NV_P0, 0, 60, 1
    nv_lop_and     60, 60, 57                ; (row_a < M) & (ak < K)
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 60, 43
    nv_imad        60, 56, 28, 45            ; normal: row_a * K + ak
    nv_bra_p       NV_P2, 1, a_norm_ok       ; uniform transA branch (100% convergent!)
    nv_imad        60, 45, 26, 56            ; transA (TN): ak * M + row_a
a_norm_ok:
    nv_shl_imm     61, 60, 2
    nv_shr_u32_imm 62, 60, 30
    nv_iadd_cc     58, 36, 61
    nv_iadd_x      59, 37, 62
    nv_mov32i      61, 0
    nv_ld_e32_p    NV_P0, 0, 61, 58, 0
    nv_sts32       32, (m * 64), 61
end macro

macro emit_r4_load_b_one n
    local b_norm_ok
    nv_iadd_imm    56, 46, (n * 16)          ; r56 = col_b = cta_col + tx + n*16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 56, 27
    nv_mov32i      60, 0
    nv_mov32i_p    NV_P0, 0, 60, 1
    nv_lop_and     60, 60, 57                ; (col_b < N) & (bk < K)
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 60, 43
    nv_imad        60, 45, 27, 56            ; normal: bk * N + col_b
    nv_bra_p       NV_P3, 1, b_norm_ok       ; uniform transB branch (100% convergent!)
    nv_imad        60, 56, 28, 45            ; transB (NT): col_b * K + bk
b_norm_ok:
    nv_shl_imm     61, 60, 2
    nv_shr_u32_imm 62, 60, 30
    nv_iadd_cc     58, 38, 61
    nv_iadd_x      59, 39, 62
    nv_mov32i      61, 0
    nv_ld_e32_p    NV_P0, 0, 61, 58, 0
    nv_sts32       34, (n * 64), 61
end macro

macro emit_r4_store_one m, n
    local skip_beta
    nv_iadd_imm    56, 44, m                 ; row = cta_row + ty*4 + m
    nv_iadd_imm    62, 46, n                 ; col = cta_col + tx*4 + n
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 56, 26
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 62, 27
    nv_mov32i      60, 0
    nv_mov32i_p    NV_P0, 0, 60, 1
    nv_mov32i      61, 0
    nv_mov32i_p    NV_P1, 0, 61, 1
    nv_lop_and     60, 60, 61
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 60, 43 ; P0 = (row < M) & (col < N)
    nv_imad        60, 56, 27, 62            ; row * N + col
    nv_shl_imm     61, 60, 2
    nv_shr_u32_imm 62, 60, 30
    nv_iadd_cc     58, 40, 61
    nv_iadd_x      59, 41, 62
    nv_bra_p       NV_P2, 1, skip_beta       ; P2 reused in epilogue = uniform beta=1!
    nv_mov32i      61, 0
    nv_ld_e32_p    NV_P0, 0, 61, 58, 0
    nv_fadd        (m * 4 + n), (m * 4 + n), 61
skip_beta:
    nv_st_e32_p    NV_P0, 0, 58, 0, (m * 4 + n)
end macro

macro emit_sgemm_rect4x4_sm21
    local tile_lp, no_bias
    rept 16 i:0
        nv_mov32i i, 0
    end rept
    nv_s2r         24, NV_SR_TIDX            ; tx (0..15)
    nv_s2r         25, NV_SR_TIDY            ; ty (0..15)
    nv_ldc32       26, 0, 0x0018             ; M
    nv_ldc32       27, 0, 0x001C             ; N
    nv_ldc32       28, 0, 0x0020             ; K
    nv_ldc32       29, 0, 0x0024             ; flags
    nv_ldc64       36, 0, 0x0000             ; A_va
    nv_ldc64       38, 0, 0x0008             ; B_va
    nv_ldc64       40, 0, 0x0010             ; C_va
    nv_s2r         30, NV_SR_CTAIDY
    nv_shl_imm     30, 30, 6                 ; cta_row = ctaid.y * 64
    nv_s2r         31, NV_SR_CTAIDX
    nv_shl_imm     31, 31, 6                 ; cta_col = ctaid.x * 64

    nv_lop_and_imm 56, 29, 1
    nv_isetp_u32   NV_CMP_NE, NV_P3, NV_PT, 56, NV_RZ ; P3 = uniform transB
    nv_lop_and_imm 56, 29, 4
    nv_isetp_u32   NV_CMP_NE, NV_P2, NV_PT, 56, NV_RZ ; P2 = uniform transA

    ; Shared offsets: As[k][row] stride=272B, Bs[k][col] base=0x1100 stride=256B
    nv_mov32i      56, 272
    nv_shl_imm     57, 25, 2                 ; ty * 4
    nv_imad        32, 24, 56, 57            ; s_as_st = tx*272 + ty*4
    nv_shl_imm     33, 25, 4                 ; s_as_ld = ty * 16 (16B aligned)
    nv_shl_imm     56, 25, 8                 ; ty * 256
    nv_shl_imm     57, 24, 2                 ; tx * 4
    nv_iadd        34, 56, 57
    nv_iadd_imm    34, 34, 0x1100            ; s_bs_st = 0x1100 + ty*256 + tx*4
    nv_shl_imm     35, 24, 4
    nv_iadd_imm    35, 35, 0x1100            ; s_bs_ld = 0x1100 + tx*16 (16B aligned)

    nv_iadd        44, 30, 25                ; r44 = cta_row + ty
    nv_iadd        46, 31, 24                ; r46 = cta_col + tx
    nv_mov32i      42, 0                     ; k0 = 0
    nv_mov32i      43, 1                     ; const 1

tile_lp:
    nv_iadd        45, 42, 24                ; ak = k0 + tx
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 45, 28
    nv_mov32i      57, 0
    nv_mov32i_p    NV_P0, 0, 57, 1           ; r57 = (ak < K) ? 1 : 0
    rept 4 m:0
        emit_r4_load_a_one m
    end rept

    nv_iadd        45, 42, 25                ; bk = k0 + ty
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 45, 28
    nv_mov32i      57, 0
    nv_mov32i_p    NV_P0, 0, 57, 1           ; r57 = (bk < K) ? 1 : 0
    rept 4 n:0
        emit_r4_load_b_one n
    end rept
    nv_bar_sync    0

    nv_lds128      16, 33, 0
    nv_lds128      20, 35, 0
    rept 8 p:0
        emit_r4_kstep (p * 2),     16, 20, 48, 52
        emit_r4_kstep (p * 2 + 1), 48, 52, 16, 20
    end rept
    nv_bar_sync    0

    nv_iadd_imm    42, 42, 16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 42, 28
    nv_bra_p       NV_P0, 0, tile_lp

    ; Epilogue: r44 = cta_row + ty*4, r46 = cta_col + tx*4
    nv_shl_imm     56, 25, 2
    nv_iadd        44, 30, 56
    nv_shl_imm     56, 24, 2
    nv_iadd        46, 31, 56

    ; Optional bias (flags & 2): add bias[col_n] to all 4 rows in column n
    nv_lop_and_imm 56, 29, 2
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 56, NV_RZ
    nv_bra_p       NV_P0, 0, no_bias
    nv_ldc64       58, 0, 0x0028             ; bias_va
    rept 4 n:0
        nv_iadd_imm    60, 46, n
        nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 60, 27
        nv_shl_imm     61, 60, 2
        nv_iadd_cc     56, 58, 61
        nv_iadd_x      57, 59, NV_RZ
        nv_mov32i      61, 0
        nv_ld_e32_p    NV_P0, 0, 61, 56, 0
        rept 4 m:0
            nv_fadd    (m * 4 + n), (m * 4 + n), 61
        end rept
    end rept
no_bias:
    nv_lop_and_imm 56, 29, 8
    nv_isetp_u32   NV_CMP_NE, NV_P2, NV_PT, 56, NV_RZ ; P2 = uniform beta_add_c!
    rept 4 m:0
        rept 4 n:0
            emit_r4_store_one m, n
        end rept
    end rept
    nv_membar_gl
    nv_exit
end macro

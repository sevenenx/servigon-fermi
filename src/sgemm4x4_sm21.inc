; =============================================================================
; sgemm4x4_sm21.inc - High-Perf 4x4 Register-Blocked 64x64 Tiled FP32 SGEMM
;   Block=(16,16,1)=256T, Grid=(N/64,N/64,1), Shared=8448B (As[16][65]+Bs[16][64])
;   16 FFMA accumulators/thread (r0..r15), 0 bank conflicts, 16x unrolled k-loop
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32, multiple of 64)
; =============================================================================
macro emit_sgemm4x4_sm21
    local tile_lp
    ; Zero 16 output accumulators r0..r15 (c[m][n] = r(m*4+n))
    rept 16 i:0
        nv_mov32i  i, 0
    end rept

    nv_s2r         24, NV_SR_TIDX            ; r24 = tx (0..15)
    nv_s2r         25, NV_SR_TIDY            ; r25 = ty (0..15)
    nv_ldc32       26, 0, 0x0018             ; r26 = N
    nv_s2r         27, NV_SR_CTAIDY
    nv_shl_imm     27, 27, 6                 ; r27 = cta_row = ctaid.y * 64
    nv_s2r         28, NV_SR_CTAIDX
    nv_shl_imm     28, 28, 6                 ; r28 = cta_col = ctaid.x * 64

    ; Shared-memory offsets (As padded stride=260B -> 0 bank conflicts!)
    nv_mov32i      44, 260
    nv_shl_imm     31, 25, 2                 ; r31 = s_as_ld = ty * 4
    nv_imad        29, 24, 44, 31            ; r29 = s_as_st = tx*260 + ty*4
    nv_shl_imm     32, 24, 2                 ; r32 = s_bs_ld = tx * 4
    nv_shl_imm     44, 25, 8                 ; ty * 256
    nv_iadd        30, 44, 32                ; r30 = s_bs_st = ty*256 + tx*4

    ; r34:r35 = &A[cta_row + ty, tx]
    nv_iadd        44, 27, 25
    nv_imad        44, 44, 26, 24
    nv_shl_imm     45, 44, 2
    nv_shr_u32_imm 46, 44, 30
    nv_ldc64       34, 0, 0x0000
    nv_iadd_cc     34, 34, 45
    nv_iadd_x      35, 35, 46

    ; r36:r37 = &B[ty, cta_col + tx]
    nv_iadd        44, 28, 24
    nv_imad        44, 25, 26, 44
    nv_shl_imm     45, 44, 2
    nv_shr_u32_imm 46, 44, 30
    nv_ldc64       36, 0, 0x0008
    nv_iadd_cc     36, 36, 45
    nv_iadd_x      37, 37, 46

    nv_shl_imm     38, 26, 6                 ; r38 = stride16 = 16 * N * 4
    nv_mov32i      39, 0                     ; r39 = k_base
    nv_mov32i      40, 64                    ; r40 = 64 (16 floats step for A)

tile_lp:
    ; Load 4 rows of A tile (coalesced along tx) into r16..r19
    nv_mov         42, 34
    nv_mov         43, 35
    nv_ld_e32      16, 42, 0
    nv_iadd_cc     42, 42, 38
    nv_iadd_x      43, 43, NV_RZ
    nv_ld_e32      17, 42, 0
    nv_iadd_cc     42, 42, 38
    nv_iadd_x      43, 43, NV_RZ
    nv_ld_e32      18, 42, 0
    nv_iadd_cc     42, 42, 38
    nv_iadd_x      43, 43, NV_RZ
    nv_ld_e32      19, 42, 0

    ; Load 4 cols of B tile (coalesced along tx, imm offsets) into r20..r23
    nv_ld_e32      20, 36, 0
    nv_ld_e32      21, 36, 64
    nv_ld_e32      22, 36, 128
    nv_ld_e32      23, 36, 192

    ; Store A transposed to As[tx][ty+m*16], B to Bs[ty][tx+n*16] (0 conflicts)
    rept 4 m:0
        nv_sts32   29, (m * 64), (16 + m)
        nv_sts32   30, (0x1040 + m * 64), (20 + m)
    end rept
    nv_bar_sync    0

    ; 16x unrolled 4x4 outer-product FMA (16 independent FFMA per 8 LDS!)
    rept 16 k:0
        rept 4 m:0
            nv_lds32 (16 + m), 31, (k * 260 + m * 64)
            nv_lds32 (20 + m), 32, (0x1040 + k * 256 + m * 64)
        end rept
        rept 4 m:0
            rept 4 n:0
                nv_ffma (m * 4 + n), (16 + m), (20 + n), (m * 4 + n)
            end rept
        end rept
    end rept

    nv_bar_sync    0
    nv_iadd_cc     34, 34, 40                ; A_ptr += 64
    nv_iadd_x      35, 35, NV_RZ
    nv_iadd_cc     36, 36, 38                ; B_ptr += 16 * N * 4
    nv_iadd_x      37, 37, NV_RZ
    nv_iadd_imm    39, 39, 16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 39, 26
    nv_bra_p       NV_P0, 0, tile_lp

    ; Store 4x4 output tile to C[cta_row + ty + m*16, cta_col + tx + n*16]
    nv_iadd        44, 27, 25
    nv_iadd        45, 28, 24
    nv_imad        44, 44, 26, 45
    nv_shl_imm     45, 44, 2
    nv_shr_u32_imm 46, 44, 30
    nv_ldc64       42, 0, 0x0010
    nv_iadd_cc     42, 42, 45
    nv_iadd_x      43, 43, 46
    rept 4 m:0
        nv_st_e32  42, 0, (m * 4 + 0)
        nv_st_e32  42, 64, (m * 4 + 1)
        nv_st_e32  42, 128, (m * 4 + 2)
        nv_st_e32  42, 192, (m * 4 + 3)
        if m < 3
            nv_iadd_cc 42, 42, 38
            nv_iadd_x  43, 43, NV_RZ
        end if
    end rept
    nv_membar_gl
    nv_exit
end macro

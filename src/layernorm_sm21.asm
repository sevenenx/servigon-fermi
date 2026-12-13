; =============================================================================
; layernorm_sm21.asm - 100% Convergent Fused Row-Wise LayerNorm (sm_21)
;   y[r,c] = ((x[r,c] - mean_r) * rsqrt(var_r + eps)) * gamma[c] + beta[c]
;   Uniform base loops + predicated loads/stores -> works for ANY cols >= 1!
;   Grid=(rows, 1, 1), Block=(256, 1, 1), Shared=1024B, GPR=32
;   CB0[0x00]=x_va, [0x08]=y_va, [0x10]=gamma_va, [0x18]=beta_va,
;      [0x20]=cols(u32), [0x24]=inv_cols(f32), [0x28]=eps(f32)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

ln_entry:
    nv_s2r         0,  NV_SR_TIDX
    nv_s2r         1,  NV_SR_CTAIDX
    nv_ldc32       2,  0, 0x0020             ; cols
    nv_ldc32       3,  0, 0x0024             ; inv_cols
    nv_imad        4,  1,  2,  NV_RZ
    nv_shl_imm     6,  4,  2
    nv_shr_u32_imm 7,  4,  30
    nv_ldc64       8,  0, 0x0000             ; &x[row, 0]
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  7
    nv_ldc64       10, 0, 0x0008             ; &y[row, 0]
    nv_iadd_cc     10, 10, 6
    nv_iadd_x      11, 11, 7
    nv_shl_imm     18, 0,  2

    ; Pass 1: sum(x) -> mean_r
    nv_mov32i      12, 0
    nv_mov32i      30, 0                     ; uniform base
.m_lp:
    nv_iadd        13, 30, 0
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 8,  14
    nv_iadd_x      17, 9,  NV_RZ
    nv_mov32i      15, 0
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fadd_p      NV_P0, 0, 12, 12, 15
    nv_iadd_imm    30, 30, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 30, 2
    nv_bra_p       NV_P2, 0, .m_lp

    nv_sts32       18, 0,  12
    nv_bar_sync    0
    rept 8 s:0
        nv_mov32i      19, (128 shr s)
        nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 0, 19
        nv_lds32_p     NV_P1, 0, 20, 18, ((128 shr s) * 4)
        nv_fadd_p      NV_P1, 0, 12, 12, 20
        nv_sts32_p     NV_P1, 0, 18, 0,  12
        nv_bar_sync    0
    end rept
    nv_lds32       21, NV_RZ, 0
    nv_fmul        21, 21, 3                 ; r21 = mean_r

    ; Pass 2: sum((x - mean_r)^2) -> inv_std
    nv_mov32i      12, 0
    nv_mov32i      30, 0
.v_lp:
    nv_iadd        13, 30, 0
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 8,  14
    nv_iadd_x      17, 9,  NV_RZ
    nv_mov32i      15, 0
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fsub        15, 15, 21
    nv_fmul        15, 15, 15
    nv_fadd_p      NV_P0, 0, 12, 12, 15
    nv_iadd_imm    30, 30, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 30, 2
    nv_bra_p       NV_P2, 0, .v_lp

    nv_sts32       18, 0,  12
    nv_bar_sync    0
    rept 8 s:0
        nv_mov32i      19, (128 shr s)
        nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 0, 19
        nv_lds32_p     NV_P1, 0, 20, 18, ((128 shr s) * 4)
        nv_fadd_p      NV_P1, 0, 12, 12, 20
        nv_sts32_p     NV_P1, 0, 18, 0,  12
        nv_bar_sync    0
    end rept
    nv_lds32       22, NV_RZ, 0
    nv_ldc32       23, 0, 0x0028             ; eps
    nv_ffma        22, 22, 3,  23
    nv_mufu_rsqrt  22, 22                    ; r22 = inv_std

    ; Pass 3: y[c] = ((x[c] - mean) * inv_std) * gamma[c] + beta[c]
    nv_ldc64       24, 0, 0x0010             ; gamma_va
    nv_ldc64       26, 0, 0x0018             ; beta_va
    nv_mov32i      30, 0
.n_lp:
    nv_iadd        13, 30, 0
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 8,  14
    nv_iadd_x      17, 9,  NV_RZ
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fsub        15, 15, 21
    nv_fmul        15, 15, 22
    nv_iadd_cc     16, 24, 14
    nv_iadd_x      17, 25, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 28, 16, 0
    nv_iadd_cc     16, 26, 14
    nv_iadd_x      17, 27, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 29, 16, 0
    nv_ffma        15, 15, 28, 29
    nv_iadd_cc     16, 10, 14
    nv_iadd_x      17, 11, NV_RZ
    nv_st_e32_p    NV_P0, 0, 16, 0,  15
    nv_iadd_imm    30, 30, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 30, 2
    nv_bra_p       NV_P2, 0, .n_lp
    nv_membar_gl
    nv_exit

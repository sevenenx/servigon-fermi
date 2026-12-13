; =============================================================================
; softmax_sm21.asm - 100% Convergent Fused Scaled Row-Wise Softmax (sm_21)
;   out[r, c] = exp(scale * in[r, c] - max_r) / sum_j exp(scale * in[r, j] - max_r)
;   Works for ANY cols >= 1 (uniform base loop + predicated loads/stores -> 0 div!)
;   Grid=(rows, 1, 1), Block=(256, 1, 1), Shared=1024B, GPR=32
;   CB0[0x00]=in_va, [0x08]=out_va, [0x10]=cols (u32), [0x14]=scale (f32)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

sm_entry:
    nv_s2r         0,  NV_SR_TIDX            ; r0 = tid (0..255)
    nv_s2r         1,  NV_SR_CTAIDX          ; r1 = row
    nv_ldc32       2,  0, 0x0010             ; r2 = cols
    nv_ldc32       3,  0, 0x0014             ; r3 = scale
    nv_imad        4,  1,  2,  NV_RZ         ; row * cols
    nv_shl_imm     6,  4,  2
    nv_shr_u32_imm 7,  4,  30
    nv_ldc64       8,  0, 0x0000             ; r8:9 = &in[row, 0]
    nv_iadd_cc     8,  8,  6
    nv_iadd_x      9,  9,  7
    nv_ldc64       10, 0, 0x0008             ; r10:11 = &out[row, 0]
    nv_iadd_cc     10, 10, 6
    nv_iadd_x      11, 11, 7

    ; Pass 1: uniform base loop (0..cols step 256), predicated load/fmax
    nv_mov32i      12, 0xFF7FFFFF            ; -FLT_MAX
    nv_mov32i      24, 0                     ; uniform base = 0
.max_lp:
    nv_iadd        13, 24, 0                 ; c = base + tid
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 8,  14
    nv_iadd_x      17, 9,  NV_RZ
    nv_mov32i      15, 0xFF7FFFFF
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fmul        15, 15, 3
    nv_fmax_p      NV_P0, 0, 12, 12, 15
    nv_iadd_imm    24, 24, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 24, 2
    nv_bra_p       NV_P2, 0, .max_lp

    ; Branchless 256->1 tree max reduction
    nv_shl_imm     18, 0,  2
    nv_sts32       18, 0,  12
    nv_bar_sync    0
    rept 8 s:0
        nv_mov32i      19, (128 shr s)
        nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 0, 19
        nv_lds32_p     NV_P1, 0, 20, 18, ((128 shr s) * 4)
        nv_fmax_p      NV_P1, 0, 12, 12, 20
        nv_sts32_p     NV_P1, 0, 18, 0,  12
        nv_bar_sync    0
    end rept
    nv_lds32       21, NV_RZ, 0              ; r21 = row_max

    ; Pass 2: uniform base loop, predicated exp(x*scale - row_max) + sum
    nv_mov32i      22, 0x3FB8AA3B            ; log2(e)
    nv_mov32i      12, 0                     ; local sum = 0.0f
    nv_mov32i      24, 0                     ; uniform base = 0
.sum_lp:
    nv_iadd        13, 24, 0
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 8,  14
    nv_iadd_x      17, 9,  NV_RZ
    nv_mov32i      15, 0
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fmul        15, 15, 3
    nv_fsub        15, 15, 21
    nv_fmul        15, 15, 22
    nv_preex2      15, 15
    nv_mufu_ex2    15, 15
    nv_fadd_p      NV_P0, 0, 12, 12, 15
    nv_iadd_cc     16, 10, 14
    nv_iadd_x      17, 11, NV_RZ
    nv_st_e32_p    NV_P0, 0, 16, 0,  15
    nv_iadd_imm    24, 24, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 24, 2
    nv_bra_p       NV_P2, 0, .sum_lp

    ; Branchless 256->1 tree sum reduction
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
    nv_lds32       23, NV_RZ, 0
    nv_mufu_rcp    23, 23                    ; 1.0 / row_sum

    ; Pass 3: uniform base loop, predicated normalize
    nv_mov32i      24, 0
.norm_lp:
    nv_iadd        13, 24, 0
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 2
    nv_shl_imm     14, 13, 2
    nv_iadd_cc     16, 10, 14
    nv_iadd_x      17, 11, NV_RZ
    nv_ld_e32_p    NV_P0, 0, 15, 16, 0
    nv_fmul        15, 15, 23
    nv_st_e32_p    NV_P0, 0, 16, 0,  15
    nv_iadd_imm    24, 24, 256
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 24, 2
    nv_bra_p       NV_P2, 0, .norm_lp
    nv_membar_gl
    nv_exit

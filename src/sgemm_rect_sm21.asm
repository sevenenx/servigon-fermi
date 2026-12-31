; =============================================================================
; sgemm_rect_sm21.asm - 100% Convergent General M x K x N Tiled FP32 GEMM (v6.1)
;   Supports arbitrary M, N, K + transB (flags&1) + add_bias (flags&2)
;                              + transA (flags&4, TN) + beta=1 C+=A*B (flags&8)
;   ZERO divergent branches before BAR.SYNC (100% predicated bounds loads!)
;   Block=(16,16,1), Grid=(ceil(N/16), ceil(M/16), 1), Shared=2048B, GPR=32
;   CB0: [0x00] A_va  [0x08] B_va  [0x10] C_va  [0x18] M  [0x1C] N  [0x20] K
;        [0x24] flags (bit0=transB, bit1=bias, bit2=transA, bit3=beta_add_c)
;        [0x28] bias_va
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

sgr_entry:
    nv_s2r         0,  NV_SR_TIDX            ; tx (0..15)
    nv_s2r         1,  NV_SR_TIDY            ; ty (0..15)
    nv_s2r         2,  NV_SR_CTAIDX
    nv_shl_imm     2,  2,  4
    nv_iadd        2,  2,  0                 ; col
    nv_s2r         3,  NV_SR_CTAIDY
    nv_shl_imm     3,  3,  4
    nv_iadd        3,  3,  1                 ; row
    nv_ldc32       4,  0, 0x0018             ; M
    nv_ldc32       5,  0, 0x001C             ; N
    nv_ldc32       6,  0, 0x0020             ; K
    nv_ldc32       7,  0, 0x0024             ; flags
    nv_lop_and_imm 8,  7,  1
    nv_isetp_u32   NV_CMP_NE, NV_P3, NV_PT, 8, NV_RZ ; P3 = uniform transB
    nv_lop_and_imm 8,  7,  4
    nv_isetp_u32   NV_CMP_NE, NV_P2, NV_PT, 8, NV_RZ ; P2 = uniform transA (TN)

    nv_shl_imm     9,  1,  6                 ; ty * 64
    nv_shl_imm     10, 0,  2                 ; tx * 4
    nv_iadd        11, 9,  10                ; s_st
    nv_mov32i      12, 0                     ; acc
    nv_mov32i      13, 0                     ; uniform k0
    nv_mov32i      24, 1                     ; const 1 for 2D predicate combine

.tile_lp:
    ; Branchless predicated load A (uniform branch on P2=transA is 100% convergent!)
    nv_iadd        14, 13, 0                 ; ak = k0 + tx
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 3, 4
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 14, 6
    nv_mov32i      25, 0
    nv_mov32i_p    NV_P0, 0, 25, 1
    nv_mov32i      26, 0
    nv_mov32i_p    NV_P1, 0, 26, 1
    nv_lop_and     25, 25, 26
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 25, 24   ; P0 = (row<M) & (ak<K)
    nv_imad        16, 3,  6,  14            ; normal: row * K + ak
    nv_bra_p       NV_P2, 1, .a_addr
    nv_imad        16, 14, 4,  3             ; transA (TN): ak * M + row
.a_addr:
    nv_shl_imm     18, 16, 2
    nv_shr_u32_imm 19, 16, 30
    nv_ldc64       20, 0, 0x0000
    nv_iadd_cc     20, 20, 18
    nv_iadd_x      21, 21, 19
    nv_mov32i      15, 0
    nv_ld_e32_p    NV_P0, 0, 15, 20, 0
    nv_sts32       11, 0,  15

    ; Branchless predicated load B (uniform branch on P3=transB is 100% convergent!)
    nv_iadd        14, 13, 1                 ; bk = k0 + ty
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 2, 5
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 14, 6
    nv_mov32i      25, 0
    nv_mov32i_p    NV_P0, 0, 25, 1
    nv_mov32i      26, 0
    nv_mov32i_p    NV_P1, 0, 26, 1
    nv_lop_and     25, 25, 26
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 25, 24
    nv_imad        16, 14, 5,  2             ; normal: bk * N + col
    nv_bra_p       NV_P3, 1, .b_addr
    nv_imad        16, 2,  6,  14            ; transB (NT): col * K + bk
.b_addr:
    nv_shl_imm     18, 16, 2
    nv_shr_u32_imm 19, 16, 30
    nv_ldc64       20, 0, 0x0008
    nv_iadd_cc     20, 20, 18
    nv_iadd_x      21, 21, 19
    nv_mov32i      15, 0
    nv_ld_e32_p    NV_P0, 0, 15, 20, 0
    nv_sts32       11, 0x400, 15
    nv_bar_sync    0

    rept 16 k:0
        nv_lds32   22, 9,  (k * 4)
        nv_lds32   23, 10, (0x400 + k * 64)
        nv_ffma    12, 22, 23, 12
    end rept

    nv_bar_sync    0
    nv_iadd_imm    13, 13, 16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 6
    nv_bra_p       NV_P0, 0, .tile_lp

    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 3, 4
    nv_exit_p      NV_P0, 0
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 2, 5
    nv_exit_p      NV_P0, 0
    nv_lop_and_imm 8,  7,  2
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 8, NV_RZ
    nv_bra_p       NV_P0, 0, .no_bias
    nv_shl_imm     18, 2,  2
    nv_ldc64       20, 0, 0x0028
    nv_iadd_cc     20, 20, 18
    nv_iadd_x      21, 21, NV_RZ
    nv_ld_e32      22, 20, 0
    nv_fadd        12, 12, 22
.no_bias:
    nv_imad        16, 3,  5,  2
    nv_shl_imm     18, 16, 2
    nv_shr_u32_imm 19, 16, 30
    nv_ldc64       20, 0, 0x0010
    nv_iadd_cc     20, 20, 18
    nv_iadd_x      21, 21, 19
    nv_lop_and_imm 8,  7,  8
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 8, NV_RZ
    nv_bra_p       NV_P0, 0, .no_beta
    nv_ld_e32      22, 20, 0                 ; in-VRAM beta=1 accumulate: C += A*B!
    nv_fadd        12, 12, 22
.no_beta:
    nv_st_e32      20, 0,  12
    nv_membar_gl
    nv_exit

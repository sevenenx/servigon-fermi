; =============================================================================
; idct8x8_sm21.asm - IEEE-1180 2D 8x8 IDCT + Motion Comp Residual Add + Clamp
; 1 CTA (64 threads = 8x8 block) per macroblock in shared memory (512 B smem).
; Pass 1: Row 1D IDCT  T[r,c] = sum_{k=0..7} X[r,k] * C[k,c]
; Pass 2: Col 1D IDCT  Y[r,c] = clamp(sum_{k=0..7} T[k,c] * C[k,r] + Pred[r,c], 0, 255)
; CB0: [0x00]=coeff_va(u64), [0x08]=pred_va(u64), [0x10]=out_va(u64),
;      [0x18]=cos_va(u64),   [0x20]=n_blocks(u32), [0x24]=has_pred(u32)
; Grid: (n_blocks, 1, 1), Block: (64, 1, 1), Shared: 512 B
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

    nv_s2r         0,  NV_SR_CTAIDX          ; r0 = blk_idx
    nv_ldc32       1,  0,  0x0020            ; r1 = n_blocks
    nv_isetp_u32   NV_CMP_GE, 0, 7, 0, 1
    nv_exit_p      0,  0

    nv_s2r         2,  NV_SR_TIDX            ; r2 = tid (0..63)
    nv_lop_and_imm 3,  2,  7                 ; r3 = col (0..7)
    nv_shr_u32_imm 4,  2,  3                 ; r4 = row (0..7)
    nv_shl_imm     5,  2,  2                 ; r5 = tid * 4 (smem byte off)

    ; Load cos table (64 floats) into smem[256..511]
    nv_ldc64       6,  0,  0x0018            ; cos_va
    nv_iadd_cc     6,  6,  5
    nv_iadd_x      7,  7,  NV_RZ
    nv_ld_e32      10, 6,  0
    nv_sts32       5,  256, 10               ; smem_cos[tid] = C[tid]

    ; Load block coeff[blk*64 + tid] into smem[0..255]
    nv_shl_imm     8,  0,  6                 ; blk * 64
    nv_iadd        8,  8,  2                 ; elem_idx = blk*64 + tid
    nv_shl_imm     9,  8,  2                 ; byte_off = elem_idx * 4
    nv_ldc64       6,  0,  0x0000            ; coeff_va
    nv_iadd_cc     6,  6,  9
    nv_iadd_x      7,  7,  NV_RZ
    nv_ld_e32      10, 6,  0
    nv_sts32       5,  0,  10                ; smem_x[tid] = coeff[tid]
    nv_bar_sync    0

    ; --- Pass 1: Row 1D IDCT ---
    ; acc = sum_{k=0..7} smem_x[row*8 + k] * smem_cos[k*8 + col]
    nv_shl_imm     12, 4,  5                 ; r12 = row * 32 (byte base of row)
    nv_shl_imm     13, 3,  2                 ; r13 = col * 4  (byte base of col)
    nv_mov         14, NV_RZ                 ; r14 = 0.0f accumulator
    nv_mov         15, NV_RZ                 ; r15 = k = 0
    nv_mov32i      16, 8                     ; limit = 8
.row_loop:
    nv_shl_imm     17, 15, 2                 ; k * 4
    nv_iadd        18, 12, 17                ; row*32 + k*4
    nv_lds32       19, 18, 0                 ; X[row, k]
    nv_shl_imm     17, 15, 5                 ; k * 32
    nv_iadd        18, 17, 13                ; k*32 + col*4
    nv_lds32       20, 18, 256               ; C[k, col]
    nv_ffma        14, 19, 20, 14
    nv_iadd_imm    15, 15, 1
    nv_isetp_u32   NV_CMP_LT, 0, 7, 15, 16
    nv_bra_p       0,  0,  .row_loop

    nv_bar_sync    0
    nv_sts32       5,  0,  14                ; smem_t[row, col] = acc
    nv_bar_sync    0

    ; --- Pass 2: Column 1D IDCT ---
    ; acc = sum_{k=0..7} smem_t[k*8 + col] * smem_cos[k*8 + row]
    nv_shl_imm     12, 4,  2                 ; r12 = row * 4
    nv_mov         14, NV_RZ                 ; r14 = 0.0f
    nv_mov         15, NV_RZ                 ; k = 0
.col_loop:
    nv_shl_imm     17, 15, 5                 ; k * 32
    nv_iadd        18, 17, 13                ; k*32 + col*4
    nv_lds32       19, 18, 0                 ; T[k, col]
    nv_iadd        18, 17, 12                ; k*32 + row*4
    nv_lds32       20, 18, 256               ; C[k, row]
    nv_ffma        14, 19, 20, 14
    nv_iadd_imm    15, 15, 1
    nv_isetp_u32   NV_CMP_LT, 0, 7, 15, 16
    nv_bra_p       0,  0,  .col_loop

    ; Optional Motion Compensation residual add (pred_va[blk*64 + tid])
    nv_ldc32       21, 0,  0x0024            ; has_pred
    nv_isetp_u32   NV_CMP_EQ, 0, 7, 21, NV_RZ
    nv_bra_p       0,  0,  .no_pred
    nv_ldc64       6,  0,  0x0008            ; pred_va
    nv_iadd_cc     6,  6,  9
    nv_iadd_x      7,  7,  NV_RZ
    nv_ld_e32      22, 6,  0
    nv_fadd        14, 14, 22
.no_pred:
    ; Clamp to [0.0, 255.0] and store FP32 output
    nv_mov32i      23, 0x437F0000            ; 255.0f
    nv_fmax        14, 14, NV_RZ
    nv_fmin        14, 14, 23
    nv_ldc64       6,  0,  0x0010            ; out_va
    nv_iadd_cc     6,  6,  9
    nv_iadd_x      7,  7,  NV_RZ
    nv_st_e32      6,  0,  14
    nv_exit

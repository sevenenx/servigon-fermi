; =============================================================================
; reduce_sum_sm21.asm - 128-bit Shared-Memory Tree Parallel Reduction (sm_21)
;   Each 256-thread block sums 1,024 FP32 elements (256 x float4) into Out[ctaid.x].
;   Block=(256,1,1), Grid=((n_vec4+255)/256, 1, 1), Shared=1024B, GPR=20
;   CB0[0x00]=X_ptr (u64), [0x08]=Out_ptr (u64), [0x10]=n_vec4 (u32)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

macro emit_reduce_step stride
    nv_mov32i      10, stride
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 2, 10
    nv_lds32_p     NV_P0, 0, 11, 8, (stride * 4)
    nv_fadd_p      NV_P0, 0, 0, 0, 11
    nv_sts32_p     NV_P0, 0, 8, 0, 0
    nv_bar_sync    0
end macro

reduce_sum_entry:
    nv_s2r         1,  NV_SR_CTAIDX          ; r1 = bid
    nv_s2r         2,  NV_SR_TIDX            ; r2 = tid (0..255)
    nv_shl_imm     3,  1, 8
    nv_iadd        3,  3, 2                  ; r3 = global vec4 idx
    nv_ldc32       4,  0, 0x0010             ; r4 = n_vec4
    nv_mov32i      0,  0
    nv_mov32i      12, 0
    nv_mov32i      13, 0
    nv_mov32i      14, 0
    nv_mov32i      15, 0

    ; Predicated 128-bit load (OOB threads stay 0.0f — zero divergence!)
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 3, 4
    nv_shl_imm     5,  3, 4
    nv_shr_u32_imm 9,  3, 28
    nv_ldc64       6,  0, 0x0000             ; r6:r7 = &X[idx]
    nv_iadd_cc     6,  6, 5
    nv_iadd_x      7,  7, 9
    nv_ld_e128_p   NV_P0, 0, 12, 6, 0

    ; Local 4-wide FP32 sum into r0 & store into shared[tid]
    nv_fadd        12, 12, 13
    nv_fadd        14, 14, 15
    nv_fadd        0,  12, 14
    nv_shl_imm     8,  2, 2                  ; r8 = tid * 4
    nv_sts32       8,  0, 0
    nv_bar_sync    0

    ; 8-stage shared-memory tree reduction: 128 -> 64 -> 32 -> 16 -> 8 -> 4 -> 2 -> 1
    emit_reduce_step 128
    emit_reduce_step 64
    emit_reduce_step 32
    emit_reduce_step 16
    emit_reduce_step 8
    emit_reduce_step 4
    emit_reduce_step 2
    emit_reduce_step 1

    ; Thread 0 writes block partial sum to Out[bid]
    nv_isetp_u32   NV_CMP_EQ, NV_P0, NV_PT, 2, NV_RZ
    nv_shl_imm     5,  1, 2
    nv_ldc64       6,  0, 0x0008
    nv_iadd_cc     6,  6, 5
    nv_iadd_x      7,  7, NV_RZ
    nv_st_e32_p    NV_P0, 0, 6, 0, 0
    nv_membar_gl
    nv_exit

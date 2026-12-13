; =============================================================================
; relu_bias_sm21.asm - Vectorized 128-bit Fused AI Bias + ReLU (sm_21 SASS)
;   Y[i] = max(0.0f, X[i] + Bias[i & bias_mask])  (4 floats/thread via LD.E.128)
;   Block=(256,1,1), Grid=((n_vec4+255)/256, 1, 1), Shared=0, GPR=24
;   CB0[0x00]=X_ptr, [0x08]=Y_ptr, [0x10]=B_ptr, [0x18]=n_vec4, [0x1C]=b_vec4_mask
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

relu_bias_entry:
    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_NTIDX
    nv_s2r         2,  NV_SR_TIDX
    nv_imad        0,  0, 1, 2               ; r0 = global vec4 index
    nv_ldc32       1,  0, 0x0018             ; r1 = n_vec4
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 0, 1
    nv_exit_p      NV_P0, 0

    ; X/Y byte offset = idx * 16 (64-bit)
    nv_shl_imm     2,  0, 4
    nv_shr_u32_imm 3,  0, 28
    nv_ldc64       4,  0, 0x0000             ; r4:r5 = &X[idx]
    nv_iadd_cc     4,  4, 2
    nv_iadd_x      5,  5, 3
    nv_ldc64       6,  0, 0x0008             ; r6:r7 = &Y[idx]
    nv_iadd_cc     6,  6, 2
    nv_iadd_x      7,  7, 3

    ; Bias byte offset = (idx & bias_vec4_mask) * 16
    nv_ldc32       8,  0, 0x001C
    nv_lop_and     8,  0, 8
    nv_shl_imm     9,  8, 4
    nv_shr_u32_imm 20, 8, 28
    nv_ldc64       10, 0, 0x0010             ; r10:r11 = &B[idx & mask]
    nv_iadd_cc     10, 10, 9
    nv_iadd_x      11, 11, 20

    ; Coalesced 128-bit load of 4 floats X + 4 floats Bias
    nv_ld_e128     12, 4,  0                 ; r12..15 = X[0..3]
    nv_ld_e128     16, 10, 0                 ; r16..19 = B[0..3]

    ; Fused Add + Single-Cycle Hardware ReLU (FMNMX.MAX against RZ=+0.0f)
    nv_fadd        12, 12, 16
    nv_fadd        13, 13, 17
    nv_fadd        14, 14, 18
    nv_fadd        15, 15, 19
    nv_fmax        12, 12, NV_RZ
    nv_fmax        13, 13, NV_RZ
    nv_fmax        14, 14, NV_RZ
    nv_fmax        15, 15, NV_RZ

    nv_st_e128     6,  0,  12
    nv_membar_sys
    nv_exit

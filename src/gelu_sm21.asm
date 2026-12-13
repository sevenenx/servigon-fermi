; =============================================================================
; gelu_sm21.asm - High-Accuracy Tanh-Approx GELU on GF108M (sm_21)
;   gelu(x) = 0.5*x*(1 + tanh(sqrt(2/pi)*(x + 0.044715*x^3)))
;           = x / (1 + exp2(-2*log2(e)*sqrt(2/pi)*(x + 0.044715*x^3)))
;   Matches exact erf-GELU to < 5e-4 across all FP32!
;   CB0[0x00]=in_va, [0x08]=out_va, [0x10]=n (u32). Grid=(ceil(n/256),1,1), Blk=256
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

gelu_entry:
    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_NTIDX
    nv_s2r         2,  NV_SR_TIDX
    nv_imad        0,  0,  1,  2
    nv_ldc32       3,  0, 0x0010
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 0, 3
    nv_exit_p      NV_P0, 0

    nv_shl_imm     4,  0,  2
    nv_shr_u32_imm 5,  0,  30
    nv_ldc64       6,  0, 0x0000
    nv_iadd_cc     6,  6,  4
    nv_iadd_x      7,  7,  5
    nv_ld_e32      8,  6,  0                 ; r8 = x

    nv_mov32i      9,  0x3D372713            ; 0.044715f
    nv_mov32i      10, 0xC013577A            ; -2*log2(e)*sqrt(2/pi) = -2.302214f
    nv_mov32i      11, 0x3F800000            ; 1.0f
    nv_fmul        12, 8,  8                 ; x^2
    nv_ffma        12, 12, 9,  11            ; 1 + 0.044715*x^2
    nv_fmul        12, 12, 8                 ; x + 0.044715*x^3
    nv_fmul        12, 12, 10                ; -2*log2(e)*u
    nv_preex2      12, 12                    ; RRO.EX2
    nv_mufu_ex2    12, 12                    ; exp(-2*u)
    nv_fadd        12, 12, 11                ; 1 + exp(-2*u)
    nv_mufu_rcp    12, 12                    ; sigmoid(2*u) = 0.5*(1 + tanh(u))
    nv_fmul        8,  8,  12                ; x * 0.5*(1 + tanh(u))

    nv_ldc64       6,  0, 0x0008
    nv_iadd_cc     6,  6,  4
    nv_iadd_x      7,  7,  5
    nv_st_e32      6,  0,  8
    nv_exit

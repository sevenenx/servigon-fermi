; =============================================================================
; sgemm_rect4x4_sm21.asm - 4x4 Register-Tiled Rectangular FP32 SGEMM (sm_21)
;   Block=(16,16,1), Grid=(ceil(N/64), ceil(M/64), 1), Shared=8448B, GPR=63
;   100% Convergent Predicated Bounds Loads for arbitrary (M, N, K) +
;   NN / NT (flags&1) / TN (flags&4) / TT (flags&5) + bias (flags&2) + beta=1 (flags&8)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'
include 'sgemm_rect4x4_sm21.inc'
emit_sgemm_rect4x4_sm21

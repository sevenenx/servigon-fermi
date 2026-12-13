; =============================================================================
; daxpy_sm21.asm - Pure Fermi sm_21 FP64 DAXPY Compute Kernel
;   for i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n):
;       y[i] = a * x[i] + y[i]
;
; CB0 parameter layout (bank 0):
;   0x00: u64 x_ptr     (f64 input array)
;   0x08: u64 y_ptr     (f64 in/out array)
;   0x10: f64 a         (scalar multiplier)
;   0x18: u32 n         (element count)
; =============================================================================
format binary as 'bin'
org 0

include 'sm21_sass.inc'

daxpy_entry:
    nv_s2r         0, NV_SR_CTAIDX           ; r0 = blockIdx.x
    nv_s2r         1, NV_SR_NTIDX            ; r1 = blockDim.x
    nv_s2r         2, NV_SR_TIDX             ; r2 = threadIdx.x
    nv_imad        0, 0, 1, 2                ; r0 = global index i
    nv_ldc32       1, 0, 0x0018              ; r1 = n
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 0, 1  ; P0 = (i >= n)
    nv_exit_p      NV_P0, 0                  ; @P0 EXIT (out of bounds)

    ; Byte offset = (u64)i * 8 -> (r4=lo, r5=hi)
    nv_shl_imm     4, 0, 3                   ; r4 = i << 3
    nv_shr_u32_imm 5, 0, 29                  ; r5 = i >> 29

    ; Compute &x[i] in (r6, r7) and &y[i] in (r8, r9)
    nv_ldc64       6, 0, 0x0000              ; (r6, r7) = x_ptr
    nv_iadd_cc     6, 6, 4
    nv_iadd_x      7, 7, 5
    nv_ldc64       8, 0, 0x0008              ; (r8, r9) = y_ptr
    nv_iadd_cc     8, 8, 4
    nv_iadd_x      9, 9, 5

    ; Load scalar a, x[i], y[i] as FP64 pairs, compute DFMA, store y[i]
    nv_ldc64       10, 0, 0x0010             ; (r10, r11) = a (f64)
    nv_ld_e64      12, 6, 0                  ; (r12, r13) = x[i] (f64)
    nv_ld_e64      14, 8, 0                  ; (r14, r15) = y[i] (f64)
    nv_dfma        14, 10, 12, 14            ; y[i] = a * x[i] + y[i]
    nv_st_e64      8, 0, 14                  ; store y[i]
    nv_membar_gl
    nv_exit

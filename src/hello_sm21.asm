; =============================================================================
; hello_sm21.asm - Minimal Fermi sm_21 Day-1 Smoke Kernel
; CB0[0x00]: u64 out_ptr  -> writes out_ptr[tid.x] = 0x1337BE00 + tid.x
; =============================================================================
format binary as 'bin'
org 0

include 'sm21_sass.inc'

hello_entry:
    nv_s2r         0, NV_SR_TIDX             ; r0 = threadIdx.x
    nv_ldc64       2, 0, 0x0000              ; (r2, r3) = c[0][0x00] (out_ptr)
    nv_shl_imm     4, 0, 2                   ; r4 = tid.x * 4 (lo)
    nv_shr_u32_imm 5, 0, 30                  ; r5 = tid.x >> 30 (hi)
    nv_iadd_cc     2, 2, 4                   ; r2 = out_ptr.lo + off.lo, set CC
    nv_iadd_x      3, 3, 5                   ; r3 = out_ptr.hi + off.hi + carry
    nv_mov32i      6, 0x1337BE00             ; r6 = 0x1337BE00
    nv_iadd        6, 6, 0                   ; r6 = 0x1337BE00 + tid.x
    nv_st_e32      2, 0, 6                   ; *(u32*)(r2:r3) = r6
    nv_membar_sys                            ; flush global store to host RAM
    nv_exit

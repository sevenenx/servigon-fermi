; =============================================================================
; fermi_run_data.inc - Descriptors & Embedded sm_21 SASS Kernels (fermi-run-sm21)
; =============================================================================
include 'sm21_sass.inc'

default_render_node db '/dev/dri/renderD128', 0
s_pass db 'fermi-run-sm21: SILICON PASS (M2MF 4K + hello_sm21 32T + FP64 DAXPY 100/128 + fence 0xCAFEBABE) vram_va=', 0
s_pb   db ' pb_bytes=', 0
s_end  db 10, 0
s_fail db 'fermi-run-sm21: FAIL code=', 0
s_nl   db 10, 0

align 8
f64_two_half dq 0x4004000000000000           ; 2.5 (IEEE-754 f64)
m2_desc:
    dq 0, 0
    dd 4096, 1
cb_hello:
    dq 0, 0
cb_daxpy:
    dq 0, 0, 0x4004000000000000
    dd 100, 0
cp_hello:
    dq 0, 0
    dd 256, 2
    dq cb_hello
    dd 1, 1, 1, 32, 1, 1, 16, 0
cp_daxpy:
    dq 0, 0
    dd 256, 8
    dq cb_daxpy
    dd 4, 1, 1, 32, 1, 1, 16, 0

align 8
k_hello_start:
    nv_s2r         0, NV_SR_TIDX
    nv_ldc64       2, 0, 0x0000
    nv_shl_imm     4, 0, 2
    nv_shr_u32_imm 5, 0, 30
    nv_iadd_cc     2, 2, 4
    nv_iadd_x      3, 3, 5
    nv_mov32i      6, 0x1337BE00
    nv_iadd        6, 6, 0
    nv_st_e32      2, 0, 6
    nv_membar_sys
    nv_exit
k_hello_end:

align 8
k_daxpy_start:
    nv_s2r         0, NV_SR_CTAIDX
    nv_s2r         1, NV_SR_NTIDX
    nv_s2r         2, NV_SR_TIDX
    nv_imad        0, 0, 1, 2
    nv_ldc32       1, 0, 0x0018
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 0, 1
    nv_exit_p      NV_P0, 0
    nv_shl_imm     4, 0, 3
    nv_shr_u32_imm 5, 0, 29
    nv_ldc64       6, 0, 0x0000
    nv_iadd_cc     6, 6, 4
    nv_iadd_x      7, 7, 5
    nv_ldc64       8, 0, 0x0008
    nv_iadd_cc     8, 8, 4
    nv_iadd_x      9, 9, 5
    nv_ldc64       10, 0, 0x0010
    nv_ld_e64      12, 6, 0
    nv_ld_e64      14, 8, 0
    nv_dfma        14, 10, 12, 14
    nv_st_e64      8, 0, 14
    nv_membar_gl
    nv_exit
k_daxpy_end:

align 8
bo_push rb BO_DESC_SZ
bo_vram rb BO_DESC_SZ

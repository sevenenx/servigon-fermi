; =============================================================================
; fermi_client_data.inc - Embedded sm_21 Kernels & Buffers for fermi-client
; =============================================================================
include 'sm21_sass.inc'
include 'sgemm4x4_sm21.inc'
include 'dgemm_sm21.inc'

BO_GPU_VA      = 0
BO_CPU_PTR     = 8
BO_DESC_SZ     = 16
GEMM_OFF_C     = 0x800000                    ; C matrix at +8 MiB in 12 MiB arena

CODE_OFF_HELLO = 0x0000
CODE_OFF_SG4X4 = 0x1000
CODE_OFF_DGEMM = 0x3000

s_hdr      db 'fermi-client (ZERO PCI access, pure Ring-3 IPC -> fermi-daemon):', 10, 0
s_info     db '  server_heap_va=', 0
s_therm    db '  therm_c=', 0
s_mhz      db '  gpc2_mhz=', 0
s_ipc_lat  db '  ipc_hello32_roundtrip_us=', 0
s_hello_ok db '  threads=32/32 PASS', 10, 0
s_dma      db '  M2MF_0x9039_DMA_4MiB: gpu_ns=', 0
s_gbs      db '  BW_GBps=', 0
s_4512     db '  IPC_SGEMM_4x4_512x512:  gpu_ns=', 0
s_41024    db '  IPC_SGEMM_4x4_1024x1024: gpu_ns=', 0
s_d128     db '  IPC_DGEMM_1x1_128x128:  gpu_ns=', 0
s_gf       db '  GFLOPS=', 0
s_pass     db '  bit_exact=PASS', 10, 0
s_sim      db '  sim=PASS (mock daemon)', 10, 0
s_dot      db '.', 0
s_zero     db '0', 0
s_nl       db 10, 0
s_fail     db 'fermi-client: FAIL code=', 0

align 8
f32_quarter dd 0x3E800000
f64_quarter dq 0x3FD0000000000000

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
k_sg4x4_start:
    emit_sgemm4x4_sm21
k_sg4x4_end:

align 8
k_dgemm_start:
    emit_dgemm_sm21
k_dgemm_end:

align 8
cli_fd        dd -1
cli_boost     dd 0
cli_bench     dd 0
cli_shutdn    dd 0
cli_heap_va   dq 0
bo_vram       rb BO_DESC_SZ
cli_req       rb FREQ_SIZE
cli_rep       rb FREP_SIZE
cli_addr      rb 112
cb_buf        rb 64

; =============================================================================
; fermi_gemm_data.inc - Embedded sm_21 Kernels & Descriptors for fermi-gemm
; =============================================================================
include 'sm21_sass.inc'
include 'sgemm_sm21.inc'
include 'sgemm4x4_sm21.inc'
include 'dgemm_sm21.inc'

GEMM_OFF_NOOP   = 0x000000
GEMM_OFF_SGEMM  = 0x001000
GEMM_OFF_DGEMM  = 0x002000
GEMM_OFF_SG4X4  = 0x004000                   ; 8 KiB slot for 4x4 unrolled SGEMM
GEMM_OFF_CB0    = 0x008000
GEMM_OFF_TS     = 0x009000
GEMM_OFF_TLS    = 0x020000
GEMM_TLS_SIZE   = 0x020000
GEMM_OFF_A      = 0x100000
GEMM_OFF_B      = 0x200000
GEMM_OFF_C      = 0x300000

default_render_node db '/dev/dri/renderD128', 0
s_hdr   db 'fermi-gemm (GF108M sm_21, 0-libc, 48K shared-mem):', 10, 0
s_lat   db '  drm_launch_sync_us=', 0
s_s256  db '  SGEMM_1x1_256x256: gpu_ns=', 0
s_s512  db '  SGEMM_1x1_512x512: gpu_ns=', 0
s_4256  db '  SGEMM_4x4_256x256: gpu_ns=', 0
s_4512  db '  SGEMM_4x4_512x512: gpu_ns=', 0
s_d128  db '  DGEMM_1x1_128x128: gpu_ns=', 0
s_gf    db '  GFLOPS=', 0
s_pass  db '  bit_exact=PASS', 10, 0
s_dot   db '.', 0
s_zero  db '0', 0
s_nl    db 10, 0
s_fail  db 'fermi-gemm: FAIL code=', 0

align 8
f32_quarter dd 0x3E800000                    ; 0.25f
f64_quarter dq 0x3FD0000000000000            ; 0.25d

cb_gemm:
    dq 0, 0, 0                               ; A_ptr, B_ptr, C_ptr
    dd 0, 0                                  ; N, pad

cp_desc:
    dq 0, 0                                  ; code_va, cb0_va
    dd 256, 8                                ; cb0_size, cb0_words
    dq cb_gemm                               ; cb0_src
    dd 1, 1, 1, 16, 16, 1, 28, 2048          ; grid, block, gpr, shared

align 8
k_noop_start:
    nv_exit
k_noop_end:

align 8
k_sgemm_start:
    emit_sgemm_sm21
k_sgemm_end:

align 8
k_dgemm_start:
    emit_dgemm_sm21
k_dgemm_end:

align 8
k_sg4x4_start:
    emit_sgemm4x4_sm21
k_sg4x4_end:

align 8
bo_push rb BO_DESC_SZ
bo_vram rb BO_DESC_SZ

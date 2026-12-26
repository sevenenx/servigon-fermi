; =============================================================================
; fermi_bare_gemm_data.inc - Kernels, MIT Falcon Blobs & State for bare-gemm
; =============================================================================
include 'sm21_sass.inc'
include 'fermi_pfifo_tbl.inc'
include 'fermi_pgraph_tbl.inc'
include 'sgemm_sm21.inc'
include 'sgemm4x4_sm21.inc'
include 'dgemm_sm21.inc'

BO_GPU_VA      = 0
BO_CPU_PTR     = 8
BO_DESC_SZ     = 16

GEMM_OFF_NOOP  = 0x000000
GEMM_OFF_SGEMM = 0x001000
GEMM_OFF_DGEMM = 0x002000
GEMM_OFF_SG4X4 = 0x004000
GEMM_OFF_CB0   = 0x008000
GEMM_OFF_TS    = 0x009000
GEMM_OFF_TLS   = 0x020000
GEMM_TLS_SIZE  = 0x020000
GEMM_OFF_A     = 0x100000
GEMM_OFF_B     = 0x200000
GEMM_OFF_C     = 0x300000

s_hdr   db 'fermi-bare-gemm (0% nouveau, Ring-3 BAR1+PGRAPH, 0-libc, 0-RWX):', 10, 0
s_cboot db '  clock=BOOT (GPC2=540 MHz, XBAR=540 MHz)', 10, 0
s_cturb db '  clock=VBIOS_TURBO (GPC2=1575 MHz, XBAR=950 MHz, Vcore=1.0625V, therm_guard<75C)', 10, 0
s_crest db '  clock_restored=SAFE_IDLE (GPC2=540 MHz, Vcore restored)', 10, 0
s_therm db '  therm_c=', 0
s_lat   db '  bare_launch_sync_us=', 0
s_s256  db '  SGEMM_1x1_256x256: gpu_ns=', 0
s_s512  db '  SGEMM_1x1_512x512: gpu_ns=', 0
s_4256  db '  SGEMM_4x4_256x256: gpu_ns=', 0
s_4512  db '  SGEMM_4x4_512x512: gpu_ns=', 0
s_d128  db '  DGEMM_1x1_128x128: gpu_ns=', 0
s_gf    db '  GFLOPS=', 0
s_pass  db '  bit_exact=PASS', 10, 0
s_sim   db '  sim=PASS (mock BAR0/BAR1)', 10, 0
s_dot   db '.', 0
s_zero  db '0', 0
s_nl    db 10, 0
s_fail  db 'fermi-bare-gemm: FAIL code=', 0

align 8
f32_quarter dd 0x3E800000
f64_quarter dq 0x3FD0000000000000

bg_zero_pages:
    dq BG_VRAM_INST, BG_VRAM_USERD, BG_VRAM_RUNL, BG_VRAM_B1_INST
    dq BG_VRAM_INST + 0x5000, BG_VRAM_PD, BG_VRAM_SPT, BG_VRAM_B1_PD, BG_VRAM_B1_SPT
    dq BG_VRAM_WORK, BG_VRAM_WORK + 0x40000, 0

bg_chan_cfg:
    dq BG_VRAM_INST, BG_VRAM_USERD, BG_VRAM_RUNL, BG_VRAM_PD, BG_VA_WORK
    dd 9, 0

cb_gemm:
    dq 0, 0, 0
    dd 0, 0

cp_desc:
    dq 0, 0
    dd 256, 8
    dq cb_gemm
    dd 1, 1, 1, 16, 16, 1, 28, 2048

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

align 4
fw_fecs_data:   file '../fw/gf108_fecs_data.bin'
fw_fecs_data_end:
align 4
fw_fecs_code:   file '../fw/gf108_fecs_code.bin'
fw_fecs_code_end:
align 4
fw_gpccs_data:  file '../fw/gf108_gpccs_data.bin'
fw_gpccs_data_end:
align 4
fw_gpccs_code:  file '../fw/gf108_gpccs_code.bin'
fw_gpccs_code_end:
align 4
fw_gr_tables:   file '../fw/gf108_gr_tables.bin'
fw_gr_tables_end:

align 8
bg_ib_put        dd 0
bg_pb_slot       dd 0
bg_seq           dd 10
bg_want_boost    dd 0
clk_boost_active dd 0
clk_low_idle     dd 0
clk_saved_vid    dd 23
bo_vram  rb BO_DESC_SZ
bar1_ctx rb BAR1_CTX_SIZE
hal_ctx  rb HAL_CTX_SIZE

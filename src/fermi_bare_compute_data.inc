; =============================================================================
; fermi_bare_compute_data.inc - Open-Source MIT FECS/GPCCS Blobs & hello_sm21
; =============================================================================
include 'sm21_sass.inc'
include 'fermi_pfifo_tbl.inc'
include 'fermi_pgraph_tbl.inc'

s_ok   db 'fermi-bare-compute: PASS (0% nouveau, FECS+GPCCS+0x90C0+hello_sm21 32/32) ctx_sz=', 0
s_ns   db ' compute_ns=', 0
s_pb   db ' pb_bytes=', 0
s_wr   db ' mmio_writes=', 0
s_nl   db 10, 0

align 8
bc_zero_pages:
    dq BC_VRAM_INST, BC_VRAM_USERD, BC_VRAM_RUNL, BC_VRAM_B1_INST
    dq BC_VRAM_INST + 0x5000, BC_VRAM_PD, BC_VRAM_SPT, BC_VRAM_B1_PD, BC_VRAM_B1_SPT
    dq BC_VRAM_WORK, BC_VRAM_WORK + 0x3000, BC_VRAM_WORK + 0x4000
    dq BC_VRAM_WORK + 0x5000, BC_VRAM_WORK + 0x40000, 0
chan_cfg:
    dq BC_VRAM_INST, BC_VRAM_USERD, BC_VRAM_RUNL, BC_VRAM_PD, BC_VA_WORK
    dd 9, 0

cb_hello:
    dq BC_VA_OUT, 0

cp_hello:
    dq BC_VA_CODE, BC_VA_CB0
    dd 256, 2
    dq cb_hello
    dd 1, 1, 1, 32, 1, 1, 16, 0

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

; 100% Open-Source MIT Nouveau/envytools GF100/GF108 Falcon Microcode (5736 B total)
align 4
fw_fecs_data:
    file '../fw/gf108_fecs_data.bin'
fw_fecs_data_end:
align 4
fw_fecs_code:
    file '../fw/gf108_fecs_code.bin'
fw_fecs_code_end:
align 4
fw_gpccs_data:
    file '../fw/gf108_gpccs_data.bin'
fw_gpccs_data_end:
align 4
fw_gpccs_code:
    file '../fw/gf108_gpccs_code.bin'
fw_gpccs_code_end:
align 4
fw_gr_tables:
    file '../fw/gf108_gr_tables.bin'
fw_gr_tables_end:

align 8
pb_buf   rd 512                              ; 2 KiB staging pushbuffer
bar1_ctx rb BAR1_CTX_SIZE
hal_ctx  rb HAL_CTX_SIZE

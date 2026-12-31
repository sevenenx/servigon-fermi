; =============================================================================
; fermi_daemon_data.inc - MIT Falcon Blobs, Descriptors & IPC Buffers
; =============================================================================

s_ready db 'fermi-daemon v5.1: READY (0% nouveau, 480M VRAM + 512M GTT, MSI-IRQ, 0x9197, self-heal, poll() x16) sock=', 0
s_exit  db 'fermi-daemon: SHUTDOWN clean (17 MHz deep idle restored)', 10, 0
s_wdog  db 'fermi-daemon: WATCHDOG channel-0 soft-reset', 10, 0
s_err   db 'fermi-daemon: FAIL code=', 0
s_nl    db 10, 0
s_dev_fermi0 db '/dev/fermi0', 0
s_pci_drv_link db '/sys/bus/pci/devices/0000:01:00.0/driver', 0
s_r0_clash   db 'fermi-daemon: FATAL: Ring-0 fermi_bridge v6.x active (/dev/fermi0 cap 0x20); refusing to touch BAR0/Ch0!', 10, 0
s_shm_name   db 'fermi_ring', 0

align 8
fd_zero_pages:
    dq FD_VRAM_INST, FD_VRAM_USERD, FD_VRAM_RUNL, FD_VRAM_B1_INST
    dq FD_VRAM_INST + 0x5000, FD_VRAM_PD, FD_VRAM_SPT, FD_VRAM_B1_PD, FD_VRAM_B1_SPT, FD_VRAM_B1_SPT + 0x1000
    dq FD_VRAM_LPT0, FD_VRAM_LPT0 + 0x1000, FD_VRAM_LPT1, FD_VRAM_LPT1 + 0x1000
    dq FD_VRAM_B1_LPT0, FD_VRAM_B1_LPT0 + 0x1000, FD_VRAM_B1_LPT1, FD_VRAM_B1_LPT1 + 0x1000
    dq FD_VRAM_LPT2, FD_VRAM_LPT2 + 0x1000, FD_VRAM_LPT3, FD_VRAM_LPT3 + 0x1000
    dq FD_VRAM_LPT_BL, FD_VRAM_LPT_BL + 0x1000, FD_VRAM_LPT_Z, FD_VRAM_LPT_Z + 0x1000
    dq FD_VRAM_WORK, FD_VRAM_WORK + 0x40000, FD_VRAM_WORK + 0x142000
    dq FD_VRAM_WORK + 0x180000, FD_VRAM_WORK + 0x190000, 0

include 'fermi_pfifo_tbl.inc'
include 'fermi_pgraph_tbl.inc'
include 'fermi_3d_tbl.inc'

fd_chan_cfg:
    dq FD_VRAM_INST, FD_VRAM_USERD, FD_VRAM_RUNL, FD_VRAM_PD, FD_VA_WORK
    dd 9, 0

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
sock_path_ptr    dq 0
sock2_path_ptr   dq 0
srv_fd           dd -1
srv_fd2          dd -1
fd_ib_put        dd 0
fd_pb_slot       dd 0
fd_3d_slot       dd 0
fd_3d_async      dd 0
fd_cur_noreply   dd 0
fd_therm_cached  dd 50
align 8
fd_therm_tsc     dq 0
fd_seq           dd 10
fd_async_cnt     dd 0
clk_boost_active dd 0
clk_low_idle     dd 0
clk_saved_vid    dd 23
fd_pm_auto       dd 0
fd_idle_ticks    dd 0
fd_therm_cool    dd 0
fd_cur_cid       dd 0
align 8
fd_stat_launches dq 0
fd_stat_dmas     dq 0
fd_stat_gpu_ns   dq 0
fd_bridge_fd     dd -1
fd_bridge_caps   dd 0
fd_msi_armed     dd 0
fd_msi_seen      dq 0
fd_gtt_used      dq 0
fd_msi_wake_ns   dd 0
fd_sig_fd        dd -1
fd_recovering    dd 0
fd_last_pgraph_st  dd 0
fd_last_pfifo_intr dd 0
fd_ring_efd        dd -1
fd_shm_active      dd 0
fd_init_only       dd 0
align 8
fd_stat_resets   dq 0
fd_shm_rd_ptr    dq 0
fd_shm_rd_rem    dq 0
fd_shm_tab       rq 17
efd_tmp          dq 0

dma_desc   rb 24
fd_cp_desc rb 64
gtt_io_buf rb 128
fd_gtt_tab rb 1536                           ; 64 x 24B Ring-0 GTT allocations
ipc_req    rb FREQ_SIZE
ipc_rep    rb FREP_SIZE
srv_addr   rb 112
cb0_stage  rb 256
bar1_ctx   rb BAR1_CTX_SIZE
hal_ctx    rb HAL_CTX_SIZE
poll_fds   rb 160                            ; 20 x struct pollfd (srv+16cli+sig+efd+srv2)
sig_info_buf rb 128                          ; signalfd_siginfo buffer
fd_alloc_tab rb 6144                         ; 256 x 24B multi-client VRAM+Code table
ipc_chunk  rb 262144                         ; 256 KiB streaming IPC bounce buffer

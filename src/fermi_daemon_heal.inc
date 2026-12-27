; =============================================================================
; fermi_daemon_heal.inc - v5.1 Self-Healing Watchdog & Channel-0 Soft-Reset
; =============================================================================

; fd_sync_msi_seen() - PCIe MMIO barrier + sync fd_msi_seen + re-arm MSI latch
fd_sync_msi_seen:
    push rbx
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32                       ; drain posted MMIO/clock writes
    cmp dword [fd_bridge_fd], 0
    jl .done
    cmp dword [fd_msi_armed], 0
    je .done
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_INFO
    lea rdx, [gtt_io_buf]
    syscall
    test rax, rax
    js .arm
    mov rax, qword [gtt_io_buf + 56]
    mov qword [fd_msi_seen], rax
.arm:
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32                       ; Ring-0 fermi_bridge owns 0x088068 MSI re-arm!
.done:
    pop rbx
    ret

; fd_setup_chan0() -> eax (0=ok, -1=err) - binds PFIFO ch0 + 0x90C0/9039/9197
fd_setup_chan0:
    push rbx
    push r12
    mov dword [fd_ib_put], 0
    mov dword [fd_pb_slot], 0
    mov dword [fd_3d_slot], 0
    mov dword [fd_async_cnt], 0
    mov dword [fd_3d_async], 0
    lea rdi, [hal_ctx]
    xor esi, esi
    call pfifo_init_hw
    lea rdi, [hal_ctx]
    lea rsi, [fd_chan_cfg]
    call pfifo_setup_chan_vram
    mov r12d, dword [fd_seq]
    inc r12d
    mov dword [fd_seq], r12d
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_TS_OFF + 16], 0
    lea rdi, [rbx + FD_BAR1_3DPB_OFF]
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    mov esi, NV_SUBCH_M2MF
    mov edx, NV_CLASS_GF100_M2MF
    call pb_emit_bind
    mov rdi, rax
    mov rsi, FD_VA_TLS
    mov edx, 0x20000
    mov ecx, 2
    call pb_emit_compute_init
    ; Pre-bind 0x90C0 CB0 BEFORE 0x9197 init so GF108 Stage-0 CB0 never shadows VP
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_CB_SIZE
    mov ecx, 3
    call pb_put_inc
    mov dword [rdi + 0], 256
    mov dword [rdi + 4], 0
    mov dword [rdi + 8], FD_VA_CB0
    add rdi, 12
    mov edx, NV90C0_CB_BIND
    mov eax, 1
    call pb_cp1
    mov rsi, FD_VA_CODE
    mov rdx, FD_VA_TLS
    mov rcx, FD_VA_3D_RUNOUT
    mov r8, FD_VA_3D_TIC
    mov r9, FD_VA_3D_POLY
    call pb_emit_3d_init
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS + 16
    mov ecx, r12d
    call fd_emit_fence_ts
    mov rdi, rax
    mov rsi, FD_VA_3D_PB
    mov edx, r12d
    call fd_submit_raw_buf_norec
    mov dword [fd_pb_slot], 0
    pop r12
    pop rbx
    ret

; fd_recover_channel() -> eax (0=ok, -1=err) - automatic Ch0 watchdog soft-reset
fd_recover_channel:
    push rbx
    cmp dword [fd_recovering], 0
    jne .reent
    mov dword [fd_recovering], 1
    lea rdi, [hal_ctx]
    mov esi, 0x00400700                      ; NV_PGRAPH_STATUS
    call hal_mmio_rd32
    mov dword [fd_last_pgraph_st], eax
    lea rdi, [hal_ctx]
    mov esi, NV_PFIFO_INTR
    call hal_mmio_rd32
    mov dword [fd_last_pfifo_intr], eax
    lea rdi, [s_wdog]
    call io_eputs
    mov dword [fd_async_cnt], 0
    mov dword [fd_3d_async], 0
    mov dword [fd_ib_put], 0
    mov dword [fd_pb_slot], 0
    mov dword [fd_3d_slot], 0
    test r15d, r15d
    jz .done_ok
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
    lea rdi, [hal_ctx]
    call pfifo_reset_hw
    lea rdi, [hal_ctx]
    mov esi, r15d
    call pgraph_boot_falcons
    test eax, eax
    js .fail
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_INST
    mov rdx, FD_VA_GRCTX
    mov ecx, r15d
    call pgraph_bind_chan_ctx
    test eax, eax
    js .fail
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    cmp dword [fd_bridge_fd], 0
    jl .rebind
    cmp dword [fd_msi_armed], 0
    je .rebind
    mov dword [gtt_io_buf + 0], 1
    mov dword [gtt_io_buf + 4], 0
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_IRQ_CTL
    lea rdx, [gtt_io_buf]
    syscall
.rebind:
    call fd_sync_msi_seen
    call fd_setup_chan0
    test eax, eax
    js .fail
    call fd_sync_msi_seen
.done_ok:
    inc qword [fd_stat_resets]
    xor eax, eax
    jmp .out
.fail:
    mov eax, -1
.out:
    mov dword [fd_recovering], 0
    pop rbx
    ret
.reent:
    mov eax, -1
    pop rbx
    ret

; fd_wait_fence(edi=wait_seq) -> eax (0=ok, -1=timeout, auto-heals ch0; acyclic DAG!)
fd_wait_fence:
    call fd_wait_fence_raw
    test eax, eax
    jns .wf_ok
    call fd_recover_channel
    mov eax, -1
.wf_ok:
    ret

include 'fermi_daemon_v51.inc'

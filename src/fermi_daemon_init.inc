; =============================================================================
; fermi_daemon_init.inc - One-Time GF108M Hardware & Persistent Channel Setup
; =============================================================================

; fd_init_hw(rdi=bar0_path, rsi=bar1_path, edx=live_poll) -> eax (0=ok, >0 err)
fd_init_hw:
    push rbx
    push r12
    push r13
    mov r12, rdi
    mov r13, rsi
    mov r15d, edx
    mov rdi, r12
    mov esi, NV_BAR0_FULL_SIZE
    lea rdx, [hal_ctx]
    call hal_bar0_open_rw
    test rax, rax
    js .e2
    mov rdi, r13
    mov esi, FD_BAR1_MAP_SZ
    lea rdx, [bar1_ctx]
    call hal_bar1_open_rw
    test rax, rax
    js .e2
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    shr eax, 20
    and eax, 0x1FF
    cmp eax, NV_CHIP_GF108
    jne .e3
    ; Self-healing startup: ensure clean safe idle clock & reset PFIFO cleanly
    test r15d, r15d
    jz .no_heal
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
    lea rdi, [hal_ctx]
    call pfifo_reset_hw
.no_heal:
    call fd_map_240m
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_INST + 0x200
    mov rdx, FD_VRAM_PD
    call pramin_wr64
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_INST + 0x208
    mov rdx, 0x000000FFFFFFFFFF
    call pramin_wr64
    lea rdi, [hal_ctx]
    mov esi, r15d
    call pgraph_boot_falcons
    test eax, eax
    js .e14
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_INST
    mov rdx, FD_VA_GRCTX
    mov ecx, r15d
    call pgraph_bind_chan_ctx
    test eax, eax
    js .e14
    lea rdi, [hal_ctx]
    xor esi, esi
    call pfifo_init_hw
    lea rdi, [hal_ctx]
    lea rsi, [fd_chan_cfg]
    call pfifo_setup_chan_vram
    ; One-time bind of 0x90C0 (subch 0) + 0x9039 M2MF (subch 2) + 0x9197 3D (subch 1)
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
    ; Pre-bind 0x90C0 CB0 BEFORE 0x9197 init so GF108 aliased Stage-0 CB0 never shadows VP CB0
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
    mov ecx, 1
    call pb_emit_query_ts
    mov rdi, rax
    mov rsi, FD_VA_3D_PB
    mov edx, 1
    call fd_submit_raw_buf
    test eax, eax
    js .e15
    mov dword [fd_pb_slot], 0                ; reset clean 1 KiB ring after init
    call fd_gtt_init                         ; optional /dev/fermi0 512M GTT + MSI
    xor eax, eax
    jmp .out
.e2:  mov eax, 2
      jmp .out
.e3:  mov eax, 3
      jmp .out
.e14: mov eax, 14
      jmp .out
.e15: mov eax, 15
.out:
    pop r13
    pop r12
    pop rbx
    ret

; =============================================================================
; fermi_daemon_init.inc - One-Time GF108M Hardware & Persistent Channel Setup
; =============================================================================

SYS_READLINK    = 89
EX_CONFIG       = 78

; fd_check_ring0_collision() - FAIL-CLOSED guard BEFORE opening BAR0/BAR1!
; Refuses to touch BAR0/Ch0 (exit 78, 0 MMIO writes) if Ring-0 fermi_bridge v6.x
; is already active (/dev/fermi0 cap 0x20 OR PCI 01:00.0 bound to fermi_bridge).
; Skipped in offline mock mode (r15d == 0) & cold-boot Step 2.5 (uio_pci_generic).
fd_check_ring0_collision:
    test r15d, r15d
    jz .ok
    mov eax, SYS_OPEN
    lea rdi, [s_dev_fermi0]
    xor esi, esi                             ; O_RDONLY
    xor edx, edx
    syscall
    test rax, rax
    js .chk_sysfs
    push rax
    mov edi, eax
    mov esi, FERMI_IOC_INFO
    lea rdx, [gtt_io_buf]
    mov eax, SYS_IOCTL
    syscall
    mov rcx, rax
    pop rdi
    push rcx
    mov eax, SYS_CLOSE
    syscall
    pop rcx
    test rcx, rcx
    jnz .chk_sysfs
    test dword [gtt_io_buf + 48], 0x20       ; FERMI_BRIDGE_CAP_RING0_ENGINE?
    jnz .clash
.chk_sysfs:
    mov eax, SYS_READLINK
    lea rdi, [s_pci_drv_link]
    lea rsi, [gtt_io_buf]
    mov edx, 127
    syscall
    cmp rax, 12
    jl .ok
    lea r8, [gtt_io_buf + rax]
    mov rcx, 0x72625f696d726566              ; "fermi_br" (LE)
    cmp qword [r8 - 12], rcx
    jne .ok
    cmp dword [r8 - 4], 0x65676469           ; "idge" (LE)
    je .clash
.ok:
    ret
.clash:
    lea rdi, [s_r0_clash]
    call io_eputs
    mov edi, EX_CONFIG
    mov eax, SYS_EXIT
    syscall

; fd_bridge_probe_early() - open /dev/fermi0 BEFORE fd_map_240m so PRAMIN uses
; Ring-0 mutex-locked FERMI_IOC_PRAMIN_OP (bit 3) with ZERO 0x1700 KMS race!
fd_bridge_probe_early:
    mov dword [fd_bridge_fd], -1
    mov dword [fd_bridge_caps], 0
    mov dword [fd_msi_armed], 0
    mov qword [hal_ctx + HAL_PRAMIN_FD], -1
    test r15d, r15d
    jz .out
    mov eax, SYS_OPEN
    lea rdi, [s_dev_fermi0]
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .out
    mov dword [fd_bridge_fd], eax
    mov edi, eax
    mov esi, FERMI_IOC_INFO
    lea rdx, [gtt_io_buf]
    mov eax, SYS_IOCTL
    syscall
    test rax, rax
    js .close_fail
    mov rax, qword [gtt_io_buf + 56]
    mov qword [fd_msi_seen], rax
    mov eax, dword [gtt_io_buf + 48]         ; info.msi_enabled + cap bits
    mov dword [fd_bridge_caps], eax
    test eax, 8                              ; FERMI_BRIDGE_CAP_PRAMIN_LOCK?
    jz .out
    mov eax, dword [fd_bridge_fd]
    mov qword [hal_ctx + HAL_PRAMIN_FD], rax ; route ALL Ring-3 PRAMIN via Ring-0 lock!
.out:
    ret
.close_fail:
    mov eax, SYS_CLOSE
    mov edi, dword [fd_bridge_fd]
    syscall
    mov dword [fd_bridge_fd], -1
    ret

; fd_init_hw(rdi=bar0_path, rsi=bar1_path, edx=live_poll) -> eax (0=ok, >0 err)
fd_init_hw:
    push rbx
    push r12
    push r13
    mov r12, rdi
    mov r13, rsi
    mov r15d, edx
    call fd_check_ring0_collision            ; NEVER open BAR0/BAR1 if Ring-0 v6.x is active!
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
    ; Self-healing startup: open /dev/fermi0 early for Ring-0 locked PRAMIN!
    test r15d, r15d
    jz .no_heal
    call fd_bridge_probe_early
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
    mov rsi, FD_VRAM_PD
    mov edx, 3                               ; flush PRAMIN -> DDR3 + ALL_PDB TLB before FECS!
    call fermi_mmu_tlb_flush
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
    call fd_setup_chan0
    test eax, eax
    js .e15
    call fd_gtt_init                         ; optional /dev/fermi0 512M GTT + MSI
    call fd_sync_msi_seen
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

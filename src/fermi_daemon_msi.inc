; fermi_daemon_msi.inc - Hardware MSI Fence Waiter, Bridge Telemetry & Reaping
NV90C0_QUERY_INTR_BIT = 0x00100003           ; MODE_WRITE_INTR_NRHOST(3) | INTR(bit20) = NONSTALL MSI!

; fd_emit_fence_ts(rdi=pb_cur, esi=subch, rdx=ts_va, ecx=seq) -> rax
fd_emit_fence_ts:
    push rsi
    xor r8d, r8d
    call pb_emit_query_raw                   ; 1. Write 16B {seq, 0, ptimer_ns}
    pop rsi
    cmp dword [fd_msi_armed], 0
    je .done
    mov rdi, rax
    mov edx, NV90C0_QUERY_GET
    mov ecx, 1
    call pb_put_inc                          ; 2. Fire NONSTALL MSI after write!
    mov dword [rdi], NV90C0_QUERY_INTR_BIT
    lea rax, [rdi + 4]
.done:
    ret

; fd_wait_fence(edi=wait_seq) -> eax (0=ok, -1=timeout)
fd_wait_fence:
    push rbx
    push r12
    push r13
    mov r12d, edi
    test r15d, r15d
    jz .ok
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov ecx, 3072
.fast:
    cmp dword [rbx + FD_BAR1_TS_OFF + 16], r12d
    je .ok
    pause
    dec ecx
    jnz .fast
    cmp dword [fd_msi_armed], 0
    je .spin_uio
    mov r13d, 50
.msi_lp:
    cmp dword [rbx + FD_BAR1_TS_OFF + 16], r12d
    je .ok
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov byte [rax + 0x088068], 0xFF          ; ensure GF108M MSI latch is armed
    mov rax, qword [fd_msi_seen]
    inc rax
    mov qword [gtt_io_buf + 0], rax          ; min_seq = seen + 1
    mov dword [gtt_io_buf + 8], 100          ; timeout_ms = 100
    mov dword [gtt_io_buf + 12], 0
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_WAIT_IRQ
    lea rdx, [gtt_io_buf]
    syscall
    cmp dword [rbx + FD_BAR1_TS_OFF + 16], r12d
    je .msi_ok_upd
    cmp rax, 0
    jl .msi_chk_tmo
    mov rax, qword [gtt_io_buf + 16]
    mov qword [fd_msi_seen], rax
    dec r13d
    jnz .msi_lp
    jmp .tmo
.msi_ok_upd:
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov eax, dword [rax + NV_PTIMER_TIME_0]  ; exact HW PTIMER on MSI wakeup!
    sub eax, dword [rbx + FD_BAR1_TS_OFF + 24]
    mov dword [fd_msi_wake_ns], eax
    mov rax, qword [gtt_io_buf + 16]
    cmp rax, qword [fd_msi_seen]
    jbe .ok
    mov qword [fd_msi_seen], rax
    jmp .ok
.msi_chk_tmo:
    cmp rax, -4
    je .msi_lp
    dec r13d
    jnz .msi_lp
    jmp .tmo
.spin_uio:
    mov ecx, 200000000
.poll:
    cmp dword [rbx + FD_BAR1_TS_OFF + 16], r12d
    je .ok
    pause
    dec ecx
    jnz .poll
.tmo:
    mov eax, -1
    jmp .out
.ok:
    cmp dword [fd_msi_armed], 0
    je .ok_ret
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov byte [rax + 0x088068], 0xFF          ; re-arm GF108M MSI latch for next fence
.ok_ret:
    xor eax, eax
.out:
    pop r13
    pop r12
    pop rbx
    ret

; fd_gtt_free_client(edi=cid) - reaps all GTT buffers owned by dead client
fd_gtt_free_client:
    push rbx
    push r12
    push r13
    cmp dword [fd_bridge_fd], 0
    jl .done
    mov r12d, edi
    lea rbx, [fd_gtt_tab]
    xor r13d, r13d
.lp:
    cmp r13d, FD_GTT_MAX
    jae .done
    cmp dword [rbx + 20], r12d
    jne .nxt
    mov rdi, rbx
    call fd_gtt_release_slot
.nxt:
    add rbx, FD_GTT_ENT
    inc r13d
    jmp .lp
.done:
    pop r13
    pop r12
    pop rbx
    ret

; fd_op_bridge_info() - FIPC_OP_BRIDGE_INFO telemetry
fd_op_bridge_info:
    push rbx
    xor ebx, ebx
    xor r8d, r8d
    cmp dword [fd_bridge_fd], 0
    jl .fill
    mov ebx, 1
    cmp dword [fd_msi_armed], 0
    je .q_info
    or ebx, 2
.q_info:
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_INFO
    lea rdx, [gtt_io_buf]
    syscall
    test rax, rax
    js .fill
    mov r8, qword [gtt_io_buf + 56]
.fill:
    push r8
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop r8
    mov eax, dword [fd_msi_wake_ns]
    shr eax, 10                              ; ~us (ns / 1024), fits in bits [31:8]
    shl eax, 8
    or ebx, eax
    mov dword [ipc_rep + FREP_AUX], ebx
    mov rax, qword [fd_gtt_used]
    mov qword [ipc_rep + FREP_Q0], rax
    mov qword [ipc_rep + FREP_Q1], r8
    pop rbx
    ret

; fd_op_gtt_free() - FIPC_OP_GTT_FREE (a0=va_lo, a1=va_hi)
fd_op_gtt_free:
    mov eax, dword [ipc_req + FREQ_A1]
    shl rax, 32
    mov edx, dword [ipc_req + FREQ_A0]
    or rax, rdx
    mov ecx, dword [fd_cur_cid]
    lea rdx, [fd_gtt_tab]
    xor r8d, r8d
.lp:
    cmp r8d, FD_GTT_MAX
    jae .nf
    cmp dword [rdx + 20], ecx
    jne .nxt
    cmp qword [rdx + 0], rax
    jne .nxt
    mov rdi, rdx
    call fd_gtt_release_slot
    xor esi, esi
    jmp .rep
.nxt:
    add rdx, FD_GTT_ENT
    inc r8d
    jmp .lp
.nf:
    mov esi, -2
.rep:
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    ret

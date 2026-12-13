; =============================================================================
; fermi_daemon_exec.inc - Sync 0x9039 M2MF DMA & 0x90C0 Compute Executors
; =============================================================================

; fd_exec_dma() - synchronous 0x9039 M2MF linear VRAM->VRAM copy timed via PTIMER
fd_exec_dma:
    push rbx
    push r12
    call fd_parse_dma_req
    test eax, eax
    jnz .bad
    call fd_check_therm_guard
    call fd_drain_sync
    mov r12d, dword [fd_seq]
    add r12d, 2
    mov dword [fd_seq], r12d
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_TS_OFF + 16], 0
    call fd_pb_slot_cpu
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    lea ecx, [r12d - 1]
    call pb_emit_query_ts
    mov rdi, rax
    lea rsi, [dma_desc]
    call pb_emit_m2mf_copy
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS + 16
    mov ecx, r12d
    call fd_emit_fence_ts
    mov rdi, rax
    mov esi, r12d
    call fd_submit_wait
    test eax, eax
    js .tmo
    inc qword [fd_stat_dmas]
    mov rax, qword [rbx + FD_BAR1_TS_OFF + 24]
    sub rax, qword [rbx + FD_BAR1_TS_OFF + 8]
    add qword [fd_stat_gpu_ns], rax
    push rax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop rax
    mov qword [ipc_rep + FREP_Q0], rax
    mov eax, dword [ipc_req + FREQ_A2]
    mov dword [ipc_rep + FREP_AUX], eax
    pop r12
    pop rbx
    ret
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    pop r12
    pop rbx
    ret
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    pop r12
    pop rbx
    ret

; fd_exec_launch(edi=client_fd) -> eax (0=ok, -99=sock_eof)
fd_exec_launch:
    push rbx
    push r12
    call fd_parse_launch_req
    test eax, eax
    jnz .err
    call fd_check_therm_guard
    call fd_drain_sync
    mov r12d, dword [fd_seq]
    add r12d, 2
    mov dword [fd_seq], r12d
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_TS_OFF + 16], 0
    call fd_pb_slot_cpu
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    lea ecx, [r12d - 1]
    call pb_emit_query_ts
    mov rdi, rax
    lea rsi, [fd_cp_desc]
    call pb_emit_compute_launch
    mov rdi, rax
    mov edx, NV90C0_MEM_BARRIER
    mov eax, 0x1011                          ; L2->PCIe SYS barrier before fence/MSI
    call pb_cp1
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS + 16
    mov ecx, r12d
    call fd_emit_fence_ts
    mov rdi, rax
    mov esi, r12d
    call fd_submit_wait
    test eax, eax
    js .tmo
    inc qword [fd_stat_launches]
    mov rax, qword [rbx + FD_BAR1_TS_OFF + 24]
    sub rax, qword [rbx + FD_BAR1_TS_OFF + 8]
    add qword [fd_stat_gpu_ns], rax
    push rax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop rax
    mov qword [ipc_rep + FREP_Q0], rax
    xor eax, eax
    pop r12
    pop rbx
    ret
.err:
    cmp eax, -99
    je .eof
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    pop r12
    pop rbx
    ret
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    xor eax, eax
    pop r12
    pop rbx
    ret
.eof:
    pop r12
    pop rbx
    ret

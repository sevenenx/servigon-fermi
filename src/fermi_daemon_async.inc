; =============================================================================
; fermi_daemon_async.inc - True Async GPU Streams (LAUNCH_ASYNC, DMA_ASYNC, SYNC)
; Queues up to 200 back-to-back 0x90C0/0x9039 ops into the 252-slot BAR1-WC ring
; with ZERO CPU-GPU sync stalls between ops, timed by hardware PTIMER on SYNC!
; =============================================================================

; fd_drain_sync() -> rax = gpu_ns (or -1 on timeout), edx = completed ops
fd_drain_sync:
    push rbx
    push r12
    mov r12d, dword [fd_async_cnt]
    test r12d, r12d
    jz .empty
    mov eax, dword [fd_seq]
    inc eax
    mov dword [fd_seq], eax
    mov ebx, eax
    mov rcx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rcx + FD_BAR1_TS_OFF + 16], 0
    call fd_pb_slot_cpu
    mov rdi, rax
    mov edx, NV90C0_MEM_BARRIER
    mov eax, 0x1011                          ; L2->PCIe SYS barrier before sync fence
    call pb_cp1
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS + 16
    mov ecx, ebx
    call fd_emit_fence_ts
    mov rdi, rax
    mov esi, ebx
    call fd_submit_wait
    test eax, eax
    js .tmo
    mov dword [fd_async_cnt], 0
    mov dword [fd_3d_async], 0
    mov rcx, qword [bar1_ctx + BAR1_BASE]
    mov rax, qword [rcx + FD_BAR1_TS_OFF + 24]
    sub rax, qword [rcx + FD_BAR1_TS_OFF + 8]
    add qword [fd_stat_gpu_ns], rax
    mov edx, r12d
    jmp .out
.empty:
    xor eax, eax
    xor edx, edx
    jmp .out
.tmo:
    mov dword [fd_async_cnt], 0
    mov dword [fd_3d_async], 0
    mov rax, -1
    xor edx, edx
.out:
    pop r12
    pop rbx
    ret

; fd_exec_sync() - IPC handler for FIPC_OP_SYNC
fd_exec_sync:
    call fd_drain_sync
    test rax, rax
    js .tmo
    push rdx
    push rax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop rax
    pop rdx
    mov qword [ipc_rep + FREP_Q0], rax       ; total async batch PTIMER ns
    mov rax, qword [fd_stat_launches]
    mov qword [ipc_rep + FREP_Q1], rax       ; lifetime launch count
    mov dword [ipc_rep + FREP_AUX], edx      ; batch ops completed
    ret
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    ret

; fd_exec_dma_async() - IPC handler for FIPC_OP_DMA_ASYNC
fd_exec_dma_async:
    push rbx
    call fd_parse_dma_req
    test eax, eax
    jnz .bad
    cmp dword [fd_async_cnt], 200
    jb .queue
    call fd_drain_sync
    test rax, rax
    js .tmo
.queue:
    call fd_pb_slot_cpu
    mov rdi, rax
    cmp dword [fd_async_cnt], 0
    jne .emit
    mov eax, dword [fd_seq]
    inc eax
    mov dword [fd_seq], eax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    mov ecx, eax
    call pb_emit_query_ts
    mov rdi, rax
.emit:
    lea rsi, [dma_desc]
    call pb_emit_m2mf_copy
    mov rdi, rax
    call fd_submit_ring
    inc dword [fd_async_cnt]
    inc qword [fd_stat_dmas]
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [fd_async_cnt]
    mov dword [ipc_rep + FREP_AUX], eax
    pop rbx
    ret
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    pop rbx
    ret
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    pop rbx
    ret

; fd_exec_launch_async(edi=client_fd) -> eax (0=ok, -99=eof)
fd_exec_launch_async:
    push rbx
    call fd_parse_launch_req
    test eax, eax
    jnz .ret_err
    call fd_check_therm_guard
    cmp dword [fd_async_cnt], 200
    jb .queue
    call fd_drain_sync
    test rax, rax
    js .tmo
.queue:
    call fd_pb_slot_cpu
    mov rdi, rax
    cmp dword [fd_async_cnt], 0
    jne .emit
    mov eax, dword [fd_seq]
    inc eax
    mov dword [fd_seq], eax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    mov ecx, eax
    call pb_emit_query_ts
    mov rdi, rax
.emit:
    lea rsi, [fd_cp_desc]
    call pb_emit_compute_launch
    mov rdi, rax
    call fd_submit_ring
    inc dword [fd_async_cnt]
    inc qword [fd_stat_launches]
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [fd_async_cnt]
    mov dword [ipc_rep + FREP_AUX], eax
    xor eax, eax
    pop rbx
    ret
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    xor eax, eax
    pop rbx
    ret
.ret_err:
    cmp eax, -99
    je .eof
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    pop rbx
    ret
.eof:
    pop rbx
    ret

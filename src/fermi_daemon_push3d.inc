; =============================================================================
; fermi_daemon_push3d.inc - 0x9197 3D Raw Pushbuffer Executor (FIPC_OP_PUSH_RAW)
; =============================================================================

; fd_submit_raw_common(rdi=pb_end, rsi=va_base) - rings GPFIFO doorbell for 3D_PB
fd_submit_raw_common:
    push rbx
    mov rax, qword [bar1_ctx + BAR1_BASE]
    add rax, FD_BAR1_3DPB_OFF
    sub rdi, rax
    shr rdi, 2                               ; dwords
    mov rax, rsi                             ; GPU VA = FD_VA_3D_PB
    mov esi, edi
    mov rdi, rax
    xor edx, edx
    call gpfifo_make_entry
    mov ecx, dword [fd_ib_put]
    and ecx, 511
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_GP_OFF + rcx*8], rax
    sfence
    mov eax, dword [fd_ib_put]
    inc eax
    and eax, 511
    mov dword [fd_ib_put], eax
    mov dword [rbx + NV_USERD_IB_PUT], eax
    sfence
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    pop rbx
    ret

; fd_submit_raw_buf(rdi=pb_end, rsi=va_base, edx=wait_seq) -> eax (0=ok, -1=tmo)
fd_submit_raw_buf:
    push r12
    mov r12d, edx
    call fd_submit_raw_common
    mov edi, r12d
    call fd_wait_fence
    pop r12
    ret

; fd_submit_raw_buf_norec(rdi=pb_end, rsi=va_base, edx=wait_seq) -> acyclic init/heal!
fd_submit_raw_buf_norec:
    push r12
    mov r12d, edx
    call fd_submit_raw_common
    mov edi, r12d
    call fd_wait_fence_raw
    pop r12
    ret

; fd_exec_push_raw(edi=client_fd) -> eax (0=ok, -99=eof)
fd_exec_push_raw:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r13d, dword [ipc_req + FREQ_A0]      ; num_dwords (1..3800)
    test r13d, r13d
    jz .bad
    cmp r13d, 3800
    ja .bad
    mov edi, ebx
    lea rsi, [ipc_chunk]
    mov edx, r13d
    shl edx, 2
    call fd_read_payload
    test rax, rax
    js .eof
    call fd_check_therm_guard
    call fd_drain_sync
    mov r12d, dword [fd_seq]
    add r12d, 2
    mov dword [fd_seq], r12d
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_TS_OFF + 16], 0
    lea rdi, [rbx + FD_BAR1_3DPB_OFF]
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    lea ecx, [r12d - 1]
    call pb_emit_query_ts
    mov rdi, rax
    lea rsi, [ipc_chunk]
    mov ecx, r13d
    rep movsd
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS + 16
    mov ecx, r12d
    call fd_emit_fence_ts
    mov rdi, rax
    mov rsi, FD_VA_3D_PB
    mov edx, r12d
    call fd_submit_raw_buf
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
    mov dword [ipc_rep + FREP_AUX], r13d
    xor eax, eax
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.tmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.eof:
    mov eax, -99
.out:
    pop r13
    pop r12
    pop rbx
    ret

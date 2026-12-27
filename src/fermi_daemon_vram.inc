; =============================================================================
; fermi_daemon_vram.inc - 64-bit WC Streaming VRAM & Code IPC Transfer Handlers
; =============================================================================

; fd_op_wr_vram(edi=client_fd) -> eax (0=reply_ready, -1=eof)
fd_op_wr_vram:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r12d, dword [ipc_req + FREQ_A0]      ; heap offset
    mov r13d, dword [ipc_req + FREQ_A1]      ; length
    lea rax, [r12 + r13]
    cmp rax, FD_HEAP_BYTES
    ja .bad
    mov rdi, qword [bar1_ctx + BAR1_BASE]
    lea r12, [rdi + FD_BAR1_HEAP_OFF + r12]
.lp:
    test r13, r13
    jz .done
    mov rdx, 262144                          ; 256 KiB burst chunk
    cmp r13, rdx
    cmovb rdx, r13
    push rdx
    mov edi, ebx
    lea rsi, [ipc_chunk]
    call fd_read_payload
    pop rdx
    test rax, rax
    js .eof
    mov rdi, r12
    lea rsi, [ipc_chunk]
    add r12, rdx
    sub r13, rdx
    mov rcx, rdx
    shr rcx, 3
    rep movsq                                ; 64-bit PCIe WC burst combining!
    mov rcx, rdx
    and ecx, 7
    rep movsb
    jmp .lp
.done:
    sfence
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [ipc_req + FREQ_A1]
    mov dword [ipc_rep + FREP_AUX], eax
    xor eax, eax
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.eof:
    mov eax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

; fd_op_rd_vram(edi=client_fd) -> eax (0=already_sent, 1=send_rep, -1=eof)
fd_op_rd_vram:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r12d, dword [ipc_req + FREQ_A0]
    mov r13d, dword [ipc_req + FREQ_A1]
    lea rax, [r12 + r13]
    cmp rax, FD_HEAP_BYTES
    ja .bad
    call fd_drain_sync
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], r13d
    mov edi, ebx
    lea rsi, [ipc_rep]
    mov edx, FREP_SIZE
    call sock_write_all
    test rax, rax
    js .eof
    mov rdi, qword [bar1_ctx + BAR1_BASE]
    lea r12, [rdi + FD_BAR1_HEAP_OFF + r12]
.lp:
    test r13, r13
    jz .ok
    mov rdx, 262144
    cmp r13, rdx
    cmovb rdx, r13
    lea rdi, [ipc_chunk]
    mov rsi, r12
    add r12, rdx
    sub r13, rdx
    mov rcx, rdx
    test rsi, 15
    jnz .rd_tail
    mov rax, rcx
    shr rax, 6                               ; 64B WC streaming bursts (SSE4.1 MOVNTDQA)
    jz .rd_tail
    and ecx, 63
.rd_nt:
    movntdqa xmm0, dqword [rsi]
    movntdqa xmm1, dqword [rsi + 16]
    movntdqa xmm2, dqword [rsi + 32]
    movntdqa xmm3, dqword [rsi + 48]
    movdqu dqword [rdi], xmm0
    movdqu dqword [rdi + 16], xmm1
    movdqu dqword [rdi + 32], xmm2
    movdqu dqword [rdi + 48], xmm3
    add rsi, 64
    add rdi, 64
    dec rax
    jnz .rd_nt
.rd_tail:
    rep movsb
    mov edi, ebx
    lea rsi, [ipc_chunk]
    call sock_write_all
    test rax, rax
    js .eof
    jmp .lp
.ok:
    xor eax, eax
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    mov eax, 1
    jmp .out
.eof:
    mov eax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

; fd_op_up_code(edi=client_fd) -> eax (0=reply_ready, -1=eof)
fd_op_up_code:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r12d, dword [ipc_req + FREQ_A0]
    mov r13d, dword [ipc_req + FREQ_A1]
    lea rax, [r12 + r13]
    cmp rax, FD_CODE_MAX
    ja .bad
    mov edi, ebx
    lea rsi, [ipc_chunk]
    mov rdx, r13
    call fd_read_payload
    test rax, rax
    js .eof
    mov rdi, qword [bar1_ctx + BAR1_BASE]
    lea rdi, [rdi + FD_BAR1_CODE_OFF + r12]
    lea rsi, [ipc_chunk]
    mov rcx, r13
    shr rcx, 3
    rep movsq
    mov rcx, r13
    and ecx, 7
    rep movsb
    sfence
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.eof:
    mov eax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

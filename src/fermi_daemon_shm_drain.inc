; =============================================================================
; fermi_daemon_shm_drain.inc - Lockless SHM Ring Dispatcher (Zero Syscalls!)
; =============================================================================

; fd_shm_drain_all() -> eax = number of SHM requests processed
fd_shm_drain_all:
    push rbx
    push r12
    push r13
    push r14
    xor r14d, r14d                           ; processed count
    mov ebx, 1
.lp:
    cmp ebx, 17
    jae .done
    mov r12, qword [fd_shm_tab + rbx*8]
    test r12, r12
    jz .nxt
    mov r13d, dword [r12 + FSHM_CLI_SEQ]
    cmp r13d, dword [r12 + FSHM_SRV_SEQ]
    je .nxt
    lfence
    inc r14d
    mov dword [fd_cur_cid], ebx
    ; Copy 64B FermiReq from shm+64 -> ipc_req
    lea rdi, [ipc_req]
    lea rsi, [r12 + FSHM_REQ_OFF]
    mov ecx, 8
    rep movsq
    ; Reject socket-only ops (RD_VRAM, GTT_ALLOC, SHM_RING, SHUTDN)
    cmp dword [ipc_req + FREQ_MAGIC], FIPC_MAGIC
    jne .bad
    mov eax, dword [ipc_req + FREQ_OP]
    and eax, 0x7FFFFFFF
    cmp eax, FIPC_OP_RD_VRAM
    je .bad
    cmp eax, FIPC_OP_GTT_ALLOC
    je .bad
    cmp eax, FIPC_OP_SHM_RING
    je .bad
    cmp eax, FIPC_OP_SHUTDN
    je .bad
    mov eax, dword [r12 + FSHM_PLEN]
    cmp eax, FSHM_MAX_DATA
    ja .bad
    lea rcx, [r12 + FSHM_DATA_OFF]
    mov qword [fd_shm_rd_ptr], rcx
    mov qword [fd_shm_rd_rem], rax
    mov edi, -2                              ; SHM virtual fd
    call fd_dispatch_req_inner
    jmp .reply
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
.reply:
    lea rdi, [r12 + FSHM_REP_OFF]
    lea rsi, [ipc_rep]
    mov ecx, 4
    rep movsq                                ; 32B FermiRep -> SHM
    sfence
    mov dword [r12 + FSHM_SRV_SEQ], r13d
    mfence
    cmp dword [r12 + FSHM_CLI_WAIT], 0
    je .nxt
    mov eax, SYS_FUTEX
    lea rdi, [r12 + FSHM_SRV_SEQ]
    mov esi, FUTEX_WAKE
    mov edx, 1
    xor r10d, r10d
    xor r8d, r8d
    xor r9d, r9d
    syscall
.nxt:
    inc ebx
    jmp .lp
.done:
    mov eax, r14d
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

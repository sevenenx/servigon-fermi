; =============================================================================
; libfermi_shm_rpc.inc - Lockless SHM RPC Path (Spin + eventfd + futex)
; =============================================================================

; int fermi_shm_rpc(ctx, op, args, payload, plen, rep) -> status (0=ok, <0=err)
pfunc fermi_shm_rpc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [0]=efd_one(8), [8]=timespec(16), [24]=rep*, [32]=op
    mov rbx, rdi                ; ctx
    mov [rsp + 32], esi         ; op
    mov r12, rdx                ; args
    mov r13, rcx                ; payload
    mov r14, r8                 ; plen
    mov [rsp + 24], r9          ; rep*
    cmp qword [rbx + OFF_FC_TXLEN], 0
    je .no_fl
    mov rdi, rbx
    call PLT.fermi_flush_tx
    test eax, eax
    jnz .ret
.no_fl:
    mov r15, [rbx + OFF_FC_SHM] ; shm_base
    ; Build 64B FermiReq directly in shm+64
    lea rdi, [r15 + 64]
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [r15 + 64], FIPC_MAGIC
    mov eax, [rsp + 32]
    mov [r15 + 68], eax
    test r12, r12
    jz .cp_pay
    lea rdi, [r15 + 72]
    mov rsi, r12
    mov ecx, 10
    rep movsd
.cp_pay:
    mov [r15 + 12], r14d        ; FSHM_PLEN
    test r13, r13
    jz .kick
    test r14, r14
    jz .kick
    lea rdi, [r15 + 256]
    mov rsi, r13
    mov rdx, r14
    call PLT.memcpy
.kick:
    sfence
    mov r12d, [r15 + 4]         ; cli_seq
    inc r12d
    mov [r15 + 4], r12d
    mfence
    cmp dword [r15 + 16], 0     ; FSHM_SRV_SLEEP?
    je .spin
    mov qword [rsp], 1
    mov edi, [rbx + OFF_FC_REFD]
    mov rsi, rsp
    mov edx, 8
    call PLT.write
    test rax, rax
    js .spin
.spin:
    mov ecx, 2048
.sp_lp:
    cmp dword [r15 + 8], r12d   ; FSHM_SRV_SEQ == my_seq?
    je .done
    pause
    dec ecx
    jnz .sp_lp
    ; Fallback: wait via futex with 50 ms timeout slices
    mov qword [rsp + 8], 0      ; tv_sec = 0
    mov qword [rsp + 16], 50000000 ; 50 ms
    mov r13d, 80                ; up to 4.0 s total
.fw_lp:
    mov dword [r15 + 20], 1     ; FSHM_CLI_WAIT = 1
    mfence
    cmp dword [r15 + 8], r12d
    je .fw_done
    mov eax, SYS_FUTEX
    lea rdi, [r15 + 8]
    mov esi, FUTEX_WAIT
    lea edx, [r12d - 1]
    lea r10, [rsp + 8]
    xor r8d, r8d
    xor r9d, r9d
    syscall
    cmp dword [r15 + 8], r12d
    je .fw_done
    dec r13d
    jnz .fw_lp
    mov dword [r15 + 20], 0
    mov eax, -110               ; -ETIMEDOUT
    jmp .ret
.fw_done:
    mov dword [r15 + 20], 0
.done:
    lfence
    mov rdi, [rsp + 24]
    test rdi, rdi
    jz .st_only
    lea rsi, [r15 + 128]
    mov ecx, 4
    rep movsq
.st_only:
    mov ecx, [rsp + 32]
    cmp ecx, FIPC_OP_SYNC
    je .clr_a
    cmp ecx, FIPC_OP_PUSH_RAW
    je .clr_a
    cmp ecx, FIPC_OP_LAUNCH
    je .clr_a
    cmp ecx, FIPC_OP_DMA_CPY
    je .clr_a
    cmp ecx, FIPC_OP_PUSH_RAW_ASYNC
    je .set_a
    cmp ecx, FIPC_OP_LAUNCH_ASYNC
    je .set_a
    cmp ecx, FIPC_OP_DMA_ASYNC
    jne .ret_st
.set_a:
    mov dword [rbx + OFF_FC_ASYNC], 1
    jmp .ret_st
.clr_a:
    mov dword [rbx + OFF_FC_ASYNC], 0
.ret_st:
    mov eax, [r15 + 128 + REP_STATUS]
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_shm_rpc

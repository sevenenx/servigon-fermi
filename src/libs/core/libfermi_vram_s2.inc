plfunc write_bar1
    sub rsp, 48
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    mov [rsp + 4], ecx
    mov r8, rcx                 ; size
    mov rcx, rdx                ; src
    mov esi, FIPC_OP_WR_VRAM
    mov rdx, rsp
    xor r9d, r9d
    call PLT.fermi_rpc
    add rsp, 48
    pret
pendfunc write_bar1

plfunc read_bar1
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 112                ; [rsp]=req(64B), [rsp+64]=rep(32B)
    mov rbx, rdi
    mov r12, rsi                ; off
    mov r13, rdx                ; dst
    mov r14, rcx                ; size
    call PLT.fermi_flush_tx
    test eax, eax
    jnz .ret
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [rsp], FIPC_MAGIC
    mov dword [rsp + 4], FIPC_OP_RD_VRAM
    mov [rsp + 8], r12d
    mov [rsp + 12], r14d
    mov edi, [rbx + OFF_FC_FD]
    mov rsi, rsp
    mov edx, 64
    call PLT.fermi_sock_write
    test eax, eax
    jnz .ret
    mov edi, [rbx + OFF_FC_FD]
    lea rsi, [rsp + 64]
    mov edx, 32
    call PLT.fermi_sock_read
    test eax, eax
    jnz .ret
    mov eax, [rsp + 64 + REP_STATUS]
    test eax, eax
    jnz .ret
    mov edi, [rbx + OFF_FC_FD]
    mov rsi, r13
    mov rdx, r14
    call PLT.fermi_sock_read
.ret:
    add rsp, 112
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc read_bar1

plfunc ensure_stage
    push rbx
    sub rsp, 8
    mov rbx, rdi
    cmp qword [rbx + OFF_FC_STAGE], 0
    jne .ok
    mov esi, FERMI_STAGE_BYTES
    mov edx, 65536
    xor ecx, ecx
    call fermi_alloc
    mov [rbx + OFF_FC_STAGE], rax
    test rax, rax
    jz .om
.ok: xor eax, eax
    jmp .ret
.om: mov eax, -ENOMEM
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc ensure_stage

pfunc fermi_write
    cmp dword [rdi + OFF_FC_R0], 0
    je .w_sock
    xchg rsi, rdx
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_v60_userptr_dma
    pret
.w_sock:
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx
    cmp r14, 65536
    jb .no_gtt_w
    mov rax, FERMI_VA_GTT_BASE
    cmp r12, rax
    jae .no_gtt_w
    call PLT.fermi_gtt_stage_write
    cmp eax, 1
    jne .ret
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, r14
.no_gtt_w:
    mov rax, FERMI_VA_BAR1_HEAP
    cmp rsi, rax
    jb .staged
    lea r8, [rsi + rcx]
    cmp r8, FERMI_VA_BAR1_HEAP + FERMI_BAR1_BYTES
    ja .staged
    sub rsi, rax
    call write_bar1
    jmp .ret
.staged:
    call ensure_stage
    test eax, eax
    jnz .ret
    xor r15d, r15d
.l: cmp r15, r14
    jae .ok
    mov rcx, r14
    sub rcx, r15
    cmp rcx, FERMI_STAGE_BYTES
    jbe .c2
    mov ecx, FERMI_STAGE_BYTES
.c2: cmp rcx, 65536
    jbe .c3
    and rcx, -4096
.c3: mov [rsp], rcx
    mov rdi, rbx
    mov rsi, [rbx + OFF_FC_STAGE]
    sub rsi, FERMI_VA_BAR1_HEAP
    lea rdx, [r13 + r15]
    call write_bar1
    test eax, eax
    jnz .ret
    mov rcx, [rsp]
    mov rdi, rbx
    mov rsi, [rbx + OFF_FC_STAGE]
    lea rdx, [r12 + r15]
    xor r8d, r8d
    xor r9d, r9d
    call fermi_dma_copy
    test eax, eax
    jnz .ret
    add r15, [rsp]
    jmp .l
.ok: xor eax, eax
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_write

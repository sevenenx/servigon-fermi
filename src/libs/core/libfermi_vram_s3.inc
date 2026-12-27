pfunc fermi_read
    cmp dword [rdi + OFF_FC_R0], 0
    je .r_sock
    xchg rsi, rdx
    mov r8d, 1
    xor r9d, r9d
    call PLT.fermi_v60_userptr_dma
    pret
.r_sock:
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
    jb .no_gtt_r
    mov rax, FERMI_VA_GTT_BASE
    cmp r12, rax
    jae .no_gtt_r
    call PLT.fermi_gtt_stage_read
    cmp eax, 1
    jne .ret
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, r14
.no_gtt_r:
    mov rax, FERMI_VA_BAR1_HEAP
    cmp rsi, rax
    jb .staged
    lea r8, [rsi + rcx]
    cmp r8, FERMI_VA_BAR1_HEAP + FERMI_BAR1_BYTES
    ja .staged
    sub rsi, rax
    call read_bar1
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
    lea rsi, [r12 + r15]
    mov rdx, [rbx + OFF_FC_STAGE]
    xor r8d, r8d
    xor r9d, r9d
    call fermi_dma_copy
    test eax, eax
    jnz .ret
    mov rcx, [rsp]
    mov rdi, rbx
    mov rsi, [rbx + OFF_FC_STAGE]
    sub rsi, FERMI_VA_BAR1_HEAP
    lea rdx, [r13 + r15]
    call read_bar1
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
pendfunc fermi_read

pic_noexec_stack

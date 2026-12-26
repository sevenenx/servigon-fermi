.staged:
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx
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
.c3: push rcx
    mov rdi, rbx
    lea rsi, [r12 + r15]
    mov rdx, [rbx + OFF_FC_STAGE]
    xor r8d, r8d
    xor r9d, r9d
    call fermi_dma_copy
    pop rcx
    test eax, eax
    jnz .ret
    push rcx
    mov rdi, rbx
    mov rsi, [rbx + OFF_FC_STAGE]
    sub rsi, FERMI_VA_BAR1_HEAP
    lea rdx, [r13 + r15]
    call read_bar1
    pop rcx
    test eax, eax
    jnz .ret
    add r15, rcx
    jmp .l
.ok: xor eax, eax
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_read

pic_noexec_stack

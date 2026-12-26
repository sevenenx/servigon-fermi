.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cuMemcpyHtoDAsync

pfunc cuMemcpyDtoHAsync
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12, rdi                ; dst
    mov r13, rsi                ; src
    mov r14, rdx                ; n
    mov r15, rcx                ; hStream
    call PLT.fcu_cur_gpu
    test rax, rax
    jz .ic
    mov rbx, rax
    mov rdi, r12
    mov rsi, r14
    mov rdx, rsp
    call find_pin
    test rax, rax
    jz .rd
    cmp dword [rax + PIN_ISGTT], 0
    je .rd
    mov rdx, [rax + PIN_GTT + GTT_VA]
    add rdx, [rsp]
    mov rdi, rbx
    mov rsi, r13
    mov rcx, r14
    xor r8d, r8d
    test r15, r15
    setnz r8b
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    mov ecx, CUDA_ERROR_LAUNCH_FAILED
    cmovnz eax, ecx
    jmp .ret
.rd:
    mov rdi, rbx
    mov rsi, r13
    mov rdx, r12
    mov rcx, r14
    call PLT.fermi_read
    test eax, eax
    mov ecx, CUDA_ERROR_INVALID_VALUE
    cmovnz eax, ecx
    jmp .ret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cuMemcpyDtoHAsync

pic_noexec_stack

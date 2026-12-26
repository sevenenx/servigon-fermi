    mov [r15 + 0x1B8], rax
    xor eax, eax
    jmp .ret
.efail:
    mov rdi, rbx
    call PLT.free
.eop:
    mov rdi, r13
    test rdi, rdi
    jz .eop_r
    call PLT.fermi_close
.eop_r:
    mov eax, VA_STATUS_ERR_OP
    jmp .ret
.ealloc:
    mov rdi, r13
    call PLT.fermi_close
    mov eax, VA_STATUS_ERR_ALLOC
.ret:
    add rsp, 264
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc __vaDriverInit_1_20

pfunc __vaDriverInit_1_0
    call __vaDriverInit_1_20
    pret
pendfunc __vaDriverInit_1_0
pfunc __vaDriverInit_1_14
    call __vaDriverInit_1_20
    pret
pendfunc __vaDriverInit_1_14
pfunc __vaDriverInit_1_22
    call __vaDriverInit_1_20
    pret
pendfunc __vaDriverInit_1_22

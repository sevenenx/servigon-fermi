.w2:
    test dword [rbx + r12 + 0x61C004], 0x80000000
    jz .w3_init
    push rcx
    mov edi, 50
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .w2
.w3_init:
    mov ecx, 200
.w3:
    test dword [rbx + r12 + 0x61C030], 0x10000000
    jz .out
    push rcx
    mov edi, 50
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .w3
.out:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_sor_power

kmod_noexec_stack

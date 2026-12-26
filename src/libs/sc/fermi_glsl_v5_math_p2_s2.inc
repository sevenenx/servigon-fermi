; fermi_glsl_v5_math_p2_s2.inc (continuation of fermi_glsl_v5_math_p2.inc)
.c_ceil:
    mov rdi, r12
    lea rsi, [k_m_ceil]
    call PLT.strcmp
    test eax, eax
    jnz .c_sign
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    mov rsi, OP_FNEG
    mov edx, r15d
    mov ecx, r13d
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FLOOR
    mov edx, r15d
    mov ecx, r15d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_FNEG
    mov edx, r14d
    mov ecx, r15d
    xor r8d, r8d
    call se_dab
    jmp .ret_rd
.c_sign:
    mov rdi, r12
    lea rsi, [k_m_sign]
    call PLT.strcmp
    test eax, eax
    jnz .c_rad
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; z
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; p1
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax          ; m1
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; t
    mov rdi, rbx
    mov esi, [rsp]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 4]
    mov edx, F32_ONE
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 8]
    mov edx, F32_NEG_ONE
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 4
    xor ecx, ecx
    mov r8d, r13d
    mov r9d, [rsp]
    call se_setp
    mov rdi, rbx
    mov rsi, OP_SELP
    mov edx, r15d
    mov ecx, [rsp + 4]
    mov r8d, [rsp]
    xor r9d, r9d
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 1
    xor ecx, ecx
    mov r8d, r13d
    mov r9d, [rsp]
    call se_setp
    mov rdi, rbx
    mov rsi, OP_SELP
    mov edx, r14d
    mov ecx, [rsp + 8]
    mov r8d, r15d
    xor r9d, r9d
    call se_dabc
    jmp .ret_rd
.c_rad:
    mov rdi, r12
    lea rsi, [k_m_rad]
    call PLT.strcmp
    test eax, eax
    jz .do_rd
    mov rdi, r12
    lea rsi, [k_m_deg]
    call PLT.strcmp
    test eax, eax
    jnz .nf
.do_rd:
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov edx, F32_RAD2DEG
    mov eax, F32_DEG2RAD
    cmp byte [r12], 'r'
    cmove edx, eax
    mov rdi, rbx
    mov esi, r15d
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r14d
    mov ecx, r13d
    mov r8d, r15d
    call se_dab
    jmp .ret_rd
.nf:
    mov eax, 0xFFFFFFFF
    jmp .ret
.ret_rd:
    mov eax, r14d
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc v5m_scalar

; =============================================================================
; fermi_glsl_builtin_p2b.inc - bi_scalar_sfu (part 2: exp2..dFdy)
; =============================================================================

.c_exp2:
    mov rdi, r12
    lea rsi, [k_b_exp2]
    call PLT.strcmp
    test eax, eax
    jnz .c_log2
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    mov rsi, OP_PREEX2
    mov edx, r15d
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 2
    call se_dab
    jmp .ret
.c_log2:
    mov rdi, r12
    lea rsi, [k_b_log2]
    call PLT.strcmp
    test eax, eax
    jnz .c_floor
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax
    mov rdi, rbx
    mov esi, eax
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, r15d
    mov ecx, r13d
    mov r8d, [rsp]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 3
    call se_dab
    jmp .ret
.c_floor:
    mov rdi, r12
    lea rsi, [k_b_floor]
    call PLT.strcmp
    test eax, eax
    jnz .c_fract
    mov rdi, rbx
    mov rsi, OP_FLOOR
    mov edx, r14d
    mov ecx, r13d
    call se_ds26
    jmp .ret
.c_fract:
    mov rdi, r12
    lea rsi, [k_b_fract]
    call PLT.strcmp
    test eax, eax
    jnz .c_dfdx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    mov rsi, OP_FLOOR
    mov edx, r15d
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, r14d
    mov ecx, r13d
    mov r8d, r15d
    call se_dab
    jmp .ret
.c_dfdx:
    mov rdi, r12
    lea rsi, [k_b_dfdx]
    call PLT.strcmp
    test eax, eax
    jnz .c_dfdy
    mov rdi, rbx
    mov rsi, OP_DFDX
    mov edx, r14d
    mov ecx, r13d
    mov r8d, r13d
    call se_dab
    jmp .ret
.c_dfdy:
    mov rdi, r12
    lea rsi, [k_b_dfdy]
    call PLT.strcmp
    test eax, eax
    jnz .err
    mov rdi, rbx
    mov rsi, OP_DFDY
    mov edx, r14d
    mov ecx, r13d
    mov r8d, r13d
    call se_dab
    jmp .ret
.err:
    mov dword [rbx + CTX_ERR], -10
.ret:
    mov eax, r14d
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc bi_scalar_sfu

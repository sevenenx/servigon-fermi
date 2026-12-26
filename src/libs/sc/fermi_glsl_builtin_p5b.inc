; =============================================================================
; fermi_glsl_builtin_p5b.inc - fsc_emit_builtin (clamp, mix)
; =============================================================================

.c_clamp:
    cmp dword [rsp], 3
    jne .c_v5
    mov rdi, r12
    lea rsi, [k_b_clamp]
    call PLT.strcmp
    test eax, eax
    jnz .c_mix
    movzx eax, byte [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.cl_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call bi_comp
    mov r8d, eax
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 12]
    movzx ecx, byte [r13 + VAL_R + r15]
    call se_dab
    lea rdi, [r13 + SZ_VAL * 2]
    mov esi, r15d
    call bi_comp
    mov r8d, eax
    mov rdi, rbx
    mov rsi, OP_FMIN
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 12]
    call se_dab
    inc r15d
    jmp .cl_lp
.c_mix:
    mov rdi, r12
    lea rsi, [k_b_mix]
    call PLT.strcmp
    test eax, eax
    jnz .c_sstep
    movzx eax, byte [r13 + VAL_TYPE]
    movzx ecx, byte [r13 + SZ_VAL + VAL_TYPE]
    cmp eax, ecx
    cmovb eax, ecx
    mov [rsp + 8], eax
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.mx_lp:
    cmp r15d, [rsp + 8]
    jae .done
    mov rdi, r13
    mov esi, r15d
    call bi_comp
    mov [rsp + 12], eax
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call bi_comp
    mov [rsp + 16], eax
    lea rdi, [r13 + SZ_VAL * 2]
    mov esi, r15d
    call bi_comp
    mov [rsp + 20], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 24], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 24]
    mov ecx, [rsp + 16]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FFMA
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 24]
    mov r8d, [rsp + 20]
    mov r9d, [rsp + 12]
    call se_dabc
    inc r15d
    jmp .mx_lp

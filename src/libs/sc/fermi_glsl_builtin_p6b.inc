; =============================================================================
; fermi_glsl_builtin_p6b.inc - fsc_emit_builtin (smoothstep, v5, scalar SFU)
; =============================================================================

.c_sstep:
    mov rdi, r12
    lea rsi, [k_b_sstep]
    call PLT.strcmp
    test eax, eax
    jnz .c_v5
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax
    mov rdi, rbx
    mov esi, [rsp + 8]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_ONE
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 16]
    mov edx, F32_NEG_TWO
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 20]
    mov edx, F32_THREE
    call se_mov32i
    movzx eax, byte [r13 + SZ_VAL * 2 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.ss_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 24], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 28], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 32], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 36], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 40], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, r13
    mov esi, r15d
    call bi_comp
    mov [rsp + 44], eax
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call bi_comp
    mov ecx, eax
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 24]
    mov r8d, [rsp + 44]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 28]
    mov ecx, [rsp + 24]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 32]
    movzx ecx, byte [r13 + SZ_VAL * 2 + VAL_R + r15]
    mov r8d, [rsp + 44]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 32]
    mov ecx, [rsp + 32]
    mov r8d, [rsp + 28]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 32]
    mov ecx, [rsp + 32]
    mov r8d, [rsp + 8]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMIN
    mov edx, [rsp + 32]
    mov ecx, [rsp + 32]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 36]
    mov ecx, [rsp + 32]
    mov r8d, [rsp + 32]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 40]
    mov ecx, [rsp + 16]
    mov r8d, [rsp + 32]
    mov r9d, [rsp + 20]
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FMUL
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 36]
    mov r8d, [rsp + 40]
    call se_dab
    inc r15d
    jmp .ss_lp
.c_v5:
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov ecx, [rsp]
    mov r8, r14
    call PLT.fsc_emit_v5_builtin
    test eax, eax
    jnz .done
    cmp dword [rsp], 1
    jne .err11
    movzx eax, byte [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.sc_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    mov rsi, r12
    movzx edx, byte [r13 + VAL_R + r15]
    call bi_scalar_sfu
    mov [r14 + VAL_R + r15], al
    inc r15d
    jmp .sc_lp
.err11:
    mov dword [rbx + CTX_ERR], -11
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_emit_builtin

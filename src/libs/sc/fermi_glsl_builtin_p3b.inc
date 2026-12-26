; =============================================================================
; fermi_glsl_builtin_p3b.inc - fsc_emit_builtin (cross, reflect)
; =============================================================================

.c_cross:
    cmp dword [rsp], 2
    jne .c_tex
    mov rdi, r12
    lea rsi, [k_b_cross]
    call PLT.strcmp
    test eax, eax
    jnz .c_refl
    mov byte [r14 + VAL_TYPE], 3
    xor r15d, r15d
.cr_lp:
    cmp r15d, 3
    jge .done
    lea eax, [r15 + 1]
    cmp eax, 3
    jb .cr_j
    sub eax, 3
.cr_j:
    mov [rsp + 8], eax
    lea eax, [r15 + 2]
    cmp eax, 3
    jb .cr_k
    sub eax, 3
.cr_k:
    mov [rsp + 12], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 16]
    mov eax, [rsp + 8]
    movzx ecx, byte [r13 + VAL_R + rax]
    mov eax, [rsp + 12]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + rax]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    mov eax, [rsp + 12]
    movzx ecx, byte [r13 + VAL_R + rax]
    mov eax, [rsp + 8]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + rax]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 16]
    mov r8d, [rsp + 20]
    call se_dab
    inc r15d
    jmp .cr_lp
.c_refl:
    mov rdi, r12
    lea rsi, [k_b_reflect]
    call PLT.strcmp
    test eax, eax
    jnz .c_tex
    mov rdi, rbx
    lea rsi, [r13 + SZ_VAL]
    mov rdx, r13
    call bi_dot
    mov [rsp + 8], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_NEG_TWO
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 16]
    mov ecx, [rsp + 12]
    mov r8d, [rsp + 8]
    call se_dab
    movzx eax, byte [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.rf_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, eax
    mov ecx, [rsp + 16]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + r15]
    movzx r9d, byte [r13 + VAL_R + r15]
    call se_dabc
    inc r15d
    jmp .rf_lp

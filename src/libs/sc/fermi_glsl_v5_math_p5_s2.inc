; fermi_glsl_v5_math_p5_s2.inc (continuation of fermi_glsl_v5_math_p5.inc)
.mi_em:
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 4]
    movzx ecx, byte [rsp + 68]
    movzx r8d, byte [rsp + 71]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 8]
    movzx ecx, byte [rsp + 69]
    movzx r8d, byte [rsp + 70]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 12]
    mov ecx, [rsp + 4]
    mov r8d, [rsp + 8]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 16]
    mov ecx, [rsp + 12]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    movzx ecx, byte [rsp + 71]
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 24]
    movzx ecx, byte [rsp + 69]
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FNEG
    mov edx, [rsp + 24]
    mov ecx, edx
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 28]
    movzx ecx, byte [rsp + 70]
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FNEG
    mov edx, [rsp + 28]
    mov ecx, edx
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 32]
    movzx ecx, byte [rsp + 68]
    mov r8d, [rsp + 16]
    call se_dab
    mov al, [rsp + 20]
    mov [r14 + VAL_MATR], al
    mov al, [rsp + 24]
    mov [r14 + VAL_MATR + 1], al
    mov al, [rsp + 28]
    mov [r14 + VAL_MATR + 2], al
    mov al, [rsp + 32]
    mov [r14 + VAL_MATR + 3], al
    jmp .ret1
.m_trans:
    xor ecx, ecx                ; r = 0
.mt_r:
    cmp ecx, r15d
    jge .ret1
    xor edx, edx                ; k = 0
.mt_k:
    cmp edx, r15d
    jge .mt_rn
    mov eax, edx
    imul eax, r15d
    add eax, ecx
    mov r8b, [rsp + 68 + rax]
    mov eax, ecx
    imul eax, r15d
    add eax, edx
    mov [r14 + VAL_MATR + rax], r8b
    inc edx
    jmp .mt_k
.mt_rn:
    inc ecx
    jmp .mt_r
.c_sc:
    mov rdi, rbx
    mov rsi, r12
    movzx edx, byte [r13 + VAL_R]
    call v5m_scalar
    cmp eax, 0xFFFFFFFF
    je .ret0
    mov cl, [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], cl
    mov [r14 + VAL_R], al
    mov r15d, 1
.sc_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .ret1
    mov rdi, rbx
    mov rsi, r12
    movzx edx, byte [r13 + VAL_R + r15]
    call v5m_scalar
    mov [r14 + VAL_R + r15], al
    inc r15d
    jmp .sc_lp
.ret1:
    mov eax, 1
    jmp .ret
.ret0:
    xor eax, eax
.ret:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_emit_v5_builtin

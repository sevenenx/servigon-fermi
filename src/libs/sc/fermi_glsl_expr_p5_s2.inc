; fermi_glsl_expr_p5_s2.inc (continuation of fermi_glsl_expr_p5.inc)
.m2_c:
    cmp r15d, [rsp]
    jge .row_st
    mov eax, [rsp + 8]
    imul eax, [rsp]
    add eax, r15d
    mov rdi, r12
    mov rsi, OP_FFMA
    mov edx, [rsp + 12]
    movzx ecx, byte [r13 + VAL_MATR + rax]
    movzx r8d, byte [r14 + VAL_R + r15]
    mov r9d, [rsp + 12]
    call se_dabc
    inc r15d
    jmp .m2_c
.cb_m:
    movzx eax, word [r13 + VAL_CBOFF]
    mov edx, [rsp + 8]
    shl edx, 4
    add eax, edx
    mov [rsp + 16], eax         ; rb
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    mov edx, [rsp + 4]
    movzx ecx, byte [r13 + VAL_BANK]
    mov r8d, eax
    call se_ldc
    mov rdi, r12
    mov rsi, OP_FMUL
    mov edx, [rsp + 12]
    mov ecx, [rsp + 4]
    movzx r8d, byte [r14 + VAL_R]
    call se_dab
    mov r15d, 1
.cb_c:
    cmp r15d, [rsp]
    jge .row_st
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    mov edx, [rsp + 4]
    movzx ecx, byte [r13 + VAL_BANK]
    mov r8d, [rsp + 16]
    lea r8d, [r8 + r15 * 4]
    call se_ldc
    mov rdi, r12
    mov rsi, OP_FFMA
    mov edx, [rsp + 12]
    mov ecx, [rsp + 4]
    movzx r8d, byte [r14 + VAL_R + r15]
    mov r9d, [rsp + 12]
    call se_dabc
    inc r15d
    jmp .cb_c
.row_st:
    mov eax, [rsp + 8]
    mov dl, [rsp + 12]
    mov [rbx + VAL_R + rax], dl
    inc dword [rsp + 8]
    jmp .rlp
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_mat_mul_vec

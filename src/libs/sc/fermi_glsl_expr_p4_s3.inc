; fermi_glsl_expr_p4_s3.inc (continuation of fermi_glsl_expr_p4.inc)
.do_unif:
    movzx eax, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], al
    cmp eax, FSC_TY_MAT2
    jb .du_vec
    mov ax, [r13 + VAR_SLOT]
    mov [rbx + VAL_CBOFF], ax
    mov al, [r13 + VAR_BANK]
    mov [rbx + VAL_BANK], al
    mov byte [rbx + VAL_ISMAT], 1
    jmp .done
.du_vec:
    xor r14d, r14d
.du_lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r14d, eax
    jge .done
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r14], al
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    mov edx, eax
    movzx ecx, byte [r13 + VAR_BANK]
    movzx r8d, word [r13 + VAR_SLOT]
    lea r8d, [r8 + r14 * 4]
    call se_ldc
    inc r14d
    jmp .du_lp
.do_local:
    movzx ecx, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], cl
    cmp ecx, FSC_TY_MAT2
    jne .dl_vec
    mov byte [rbx + VAL_ISMAT], 2
    mov eax, [r13 + VAR_REGS]
    mov [rbx + VAL_MATR], eax
    jmp .done
.dl_vec:
    xor edx, edx
.dl_lp:
    cmp edx, ecx
    jge .done
    mov al, [r13 + VAR_REGS + rdx]
    mov [rbx + VAL_R + rdx], al
    inc edx
    jmp .dl_lp
.done:
    add rsp, 568
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_primary

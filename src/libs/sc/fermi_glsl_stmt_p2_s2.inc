; fermi_glsl_stmt_p2_s2.inc (continuation of fermi_glsl_stmt_p2.inc)
.decl_s:
    mov eax, [rbx + CTX_NVARS]
    imul r13, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea r13, [rbx + CTX_VARS + r13] ; v
    mov rdi, r13
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    mov rdi, r13
    mov rsi, rsp
    mov edx, 31
    call st_cpy_lim
    mov byte [r13 + VAR_KIND], FSC_VK_LOCAL
    mov al, [rsp + 528]
    mov [r13 + VAR_TYPE], al
    xor r14d, r14d
.ds_r:
    cmp r14d, [rsp + 532]
    jge .ds_eq
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r13 + VAR_REGS + r14], al
    inc r14d
    jmp .ds_r
.ds_eq:
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 536], eax        ; save_r
    cmp dword [rbx + CTX_TOK], FT_EQ
    jne .ds_fin
    mov rdi, rbx
    call PLT.fsc_lex_next
    lea rdi, [rsp + 64]
    mov rsi, rbx
    call PLT.fsc_parse_expr
    cmp dword [rsp + 528], FSC_TY_MAT2
    jne .ds_asg
    xor r14d, r14d
.dm2_lp:
    cmp r14d, 4
    jge .ds_fin
    mov rdi, rbx
    mov rsi, OP_MOV
    movzx edx, byte [r13 + VAR_REGS + r14]
    movzx ecx, byte [rsp + 64 + VAL_MATR + r14]
    call se_ds26
    inc r14d
    jmp .dm2_lp
.ds_asg:
    mov rdi, rbx
    lea rsi, [r13 + VAR_REGS]
    mov edx, [rsp + 528]
    lea rcx, [k_st_empty]
    mov r8d, FT_EQ
    lea r9, [rsp + 64]
    call st_assign_regs
.ds_fin:
    mov eax, [rsp + 536]
    mov [rbx + CTX_NEXTR], eax
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done
.e30:
    mov dword [rbx + CTX_ERR], -30
    jmp .done

; fermi_glsl_expr_p7_s2.inc (continuation of fermi_glsl_expr_p7.inc)
.cmp:
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rsp
    mov rsi, r12
    call ex_parse_bit
    mov rdi, r12
    mov rsi, OP_FSETP
    mov edx, r13d
    xor ecx, ecx
    movzx r8d, byte [rbx + VAL_R]
    movzx r9d, byte [rsp + VAL_R]
    call se_setp
    cmp dword [r12 + CTX_TOK], FT_QMARK
    jne .ret_a
    mov rdi, r12
    call PLT.fsc_lex_next
    lea rdi, [rsp + 32]
    mov rsi, r12
    call fsc_parse_expr
    cmp dword [r12 + CTX_TOK], FT_COLON
    jne .e25
    mov rdi, r12
    call PLT.fsc_lex_next
    jmp .p_vf
.e25:
    mov dword [r12 + CTX_ERR], -25
.p_vf:
    lea rdi, [rsp + 64]
    mov rsi, r12
    call fsc_parse_expr
    mov rdi, rbx
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    movzx r13d, byte [rsp + 32 + VAL_TYPE]
    movzx eax, byte [rsp + 64 + VAL_TYPE]
    cmp r13d, eax
    cmovb r13d, eax             ; cnt
    mov [rbx + VAL_TYPE], r13b
    xor r14d, r14d
.tlp:
    cmp r14d, r13d
    jge .ret_a
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r14], al
    xor ecx, ecx
    cmp byte [rsp + 32 + VAL_TYPE], 1
    cmovne ecx, r14d
    movzx ecx, byte [rsp + 32 + VAL_R + rcx]
    xor r8d, r8d
    cmp byte [rsp + 64 + VAL_TYPE], 1
    cmovne r8d, r14d
    movzx r8d, byte [rsp + 64 + VAL_R + r8]
    mov rdi, r12
    mov rsi, OP_SELP
    mov edx, eax
    xor r9d, r9d
    call se_dabc
    inc r14d
    jmp .tlp
.ret_a:
    mov rax, rbx
    add rsp, 96
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_parse_cond_expr

; fsc_val_t fsc_parse_expr(sret=rdi, c=rsi) -> returns rdi in rax
pfunc fsc_parse_expr
    call fsc_parse_cond_expr
    pret
pendfunc fsc_parse_expr

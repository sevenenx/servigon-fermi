; fermi_glsl_stmt_p3_s2.inc (continuation of fermi_glsl_stmt_p3.inc)
.c_op:
    mov [rsp + 532], eax        ; op
    cmp eax, FT_EQ
    jb .e31
    cmp eax, FT_DIVEQ
    ja .e31
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 536], eax        ; save_r
    lea rdi, [rsp + 64]
    mov rsi, rbx
    call PLT.fsc_parse_expr
    mov rdi, rsp
    lea rsi, [k_st_glpos]
    call PLT.strcmp
    test eax, eax
    jnz .c_glfc
    mov dword [rbx + CTX_HASPOS], 1
    lea rsi, [rbx + CTX_POSR]
    mov edx, 4
    jmp .do_asg
.c_glfc:
    mov rdi, rsp
    lea rsi, [k_st_glfc]
    call PLT.strcmp
    test eax, eax
    jnz .c_glfd
    mov dword [rbx + CTX_HASCOL], 1
    mov rax, [rbx + CTX_OUT]
    or dword [rax + PR_MRT], 1
    lea rsi, [rbx + CTX_MRTR]
    mov edx, 4
    jmp .do_asg
.c_glfd:
    mov rdi, rsp
    lea rsi, [k_st_glfd]
    call PLT.strcmp
    test eax, eax
    jnz .asg_v
    mov eax, [rsp + 528]
    cmp eax, 4
    jae .asg_v
    mov dword [rbx + CTX_HASCOL], 1
    mov ecx, eax
    mov edx, 1
    shl edx, cl
    mov rcx, [rbx + CTX_OUT]
    or [rcx + PR_MRT], edx
    shl eax, 2
    lea rsi, [rbx + CTX_MRTR + rax]
    mov edx, 4
    jmp .do_asg
.asg_v:
    cmp dword [rsp + 528], 0
    jl .asg_s
    lea rdi, [rsp + 464]
    mov esi, 64
    lea rdx, [k_st_fmt_arr]
    mov rcx, rsp
    mov r8d, [rsp + 528]
    xor eax, eax
    call PLT.snprintf
    lea rsi, [rsp + 464]
    jmp .asg_f
.asg_s:
    mov rsi, rsp
.asg_f:
    mov rdi, rbx
    call PLT.fsc_find_var
    test rax, rax
    jz .e32
    lea rsi, [rax + VAR_REGS]
    movzx edx, byte [rax + VAR_TYPE]
.do_asg:
    mov rdi, rbx
    lea rcx, [rsp + 456]
    mov r8d, [rsp + 532]
    lea r9, [rsp + 64]
    call st_assign_regs
    mov eax, [rsp + 536]
    mov [rbx + CTX_NEXTR], eax
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done
.e31:
    mov dword [rbx + CTX_ERR], -31
    jmp .done
.e32:
    mov dword [rbx + CTX_ERR], -32
    jmp .done
.e33:
    mov dword [rbx + CTX_ERR], -33
.done:
    add rsp, 568
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_parse_stmt

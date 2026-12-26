; fermi_glsl_v5_stages_p2_s3.inc (continuation of fermi_glsl_v5_stages_p2.inc)
.c_rty:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .nx_tok
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
    test eax, eax
    jz .nx_tok
    mov r13d, eax
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .nx_tok
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .nx_tok
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    call PLT.fsc_v5_parse_fn_def
    jmp .lp
.nx_tok:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp
.ok:
    xor eax, eax
    add rsp, 152
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc st5_parse_comp_globals

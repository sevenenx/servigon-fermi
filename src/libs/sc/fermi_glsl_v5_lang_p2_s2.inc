; fermi_glsl_v5_lang_p2_s2.inc (continuation of fermi_glsl_v5_lang_p2.inc)
; int fsc_v5_parse_fn_def(c=rdi, ret_ty=esi, name=rdx)
pfunc fsc_v5_parse_fn_def
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    mov r13d, esi               ; ret_ty
    mov r14, rdx                ; name
    mov eax, [rbx + CTX_NFNS]
    cmp eax, 12
    jae .e52
    imul r12, rax, SZ_FN
    inc eax
    mov [rbx + CTX_NFNS], eax
    lea r12, [rbx + CTX_FNS + r12] ; fn
    mov rdi, r12
    xor esi, esi
    mov edx, SZ_FN
    call PLT.memset
    mov rdi, r12
    mov rsi, r14
    mov edx, 31
    call lg_cpy
    mov [r12 + FN_RETTYPE], r13b
    mov rdi, rbx
    call PLT.fsc_lex_next       ; consume '('
.plp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RPAR
    je .pend
    cmp eax, FT_EOF
    je .pend
    cmp dword [rbx + CTX_ERR], 0
    jne .pend
    xor r14d, r14d              ; q = 0
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_pty
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_in]
    call PLT.strcmp
    test eax, eax
    jnz .c_out
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .chk_pty
.c_out:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_out]
    call PLT.strcmp
    test eax, eax
    jnz .c_io
    mov r14d, 1
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .chk_pty
.c_io:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_inout]
    call PLT.strcmp
    test eax, eax
    jnz .chk_pty
    mov r14d, 2
    mov rdi, rbx
    call PLT.fsc_lex_next
.chk_pty:
    xor eax, eax
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .no_pty
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
.no_pty:
    mov r15d, eax               ; pty
    test r15d, r15d
    jz .sk_p
    cmp byte [r12 + FN_NPARAMS], 6
    jae .sk_p
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_com
    movzx eax, byte [r12 + FN_NPARAMS]
    imul rdx, rax, 24
    lea rdi, [r12 + FN_PNAME + rdx]
    lea rsi, [rbx + CTX_ID]
    mov edx, 23
    call lg_cpy
    movzx eax, byte [r12 + FN_NPARAMS]
    mov [r12 + FN_PTYPE + rax], r15b
    mov [r12 + FN_PQUAL + rax], r14b
    inc al
    mov [r12 + FN_NPARAMS], al
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .c_com
.sk_p:
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_com:
    cmp dword [rbx + CTX_TOK], FT_COMMA
    jne .plp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .plp
.pend:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .c_lb
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_lb:
    cmp dword [rbx + CTX_TOK], FT_LBRC
    jne .e52
    mov rax, [rbx + CTX_P]
    dec rax
    mov [r12 + FN_BODYP], rax
    mov r14d, 1                 ; depth = 1
    mov rdi, rbx
    call PLT.fsc_lex_next
.blp:
    test r14d, r14d
    jle .ok
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_EOF
    je .ok
    cmp eax, FT_LBRC
    jne .b_rb
    inc r14d
    jmp .b_nx
.b_rb:
    cmp eax, FT_RBRC
    jne .b_nx
    dec r14d
.b_nx:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .blp
.ok:
    xor eax, eax
    jmp .ret
.e52:
    mov dword [rbx + CTX_ERR], -52
    mov eax, -1
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_parse_fn_def

; =============================================================================
; fermi_glsl_v5_lang_p2.inc - fsc_v5_decl_struct_var & fsc_v5_parse_fn_def
; =============================================================================

; int fsc_v5_decl_struct_var(c=rdi, si=esi)
pfunc fsc_v5_decl_struct_var
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 136B (odd 5 pushes -> 136%16==8):
    ; [rsp+0..31]=vname[32], [rsp+32..95]=fv[8](64B), [rsp+96..123]=val(28B), [rsp+128]=sr
    sub rsp, 136
    mov rbx, rdi
    movsxd rax, esi
    imul rax, rax, SZ_STRUCT
    lea r12, [rbx + CTX_STRUCTS + rax] ; st
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .e51
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 31
    call lg_cpy
    mov rdi, rbx
    call PLT.fsc_lex_next
    lea rdi, [rsp + 32]
    xor esi, esi
    mov edx, 64
    call PLT.memset
    xor r13d, r13d              ; f = 0
.flp:
    movzx eax, byte [r12 + STC_NFIELDS]
    cmp r13d, eax
    jge .c_eq
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .e51
    imul r14, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea r14, [rbx + CTX_VARS + r14] ; v
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    imul rax, r13, 24
    lea r8, [r12 + STC_FNAME + rax]
    mov rdi, r14
    mov esi, 32
    lea rdx, [k_l_fmt_sf]
    mov rcx, rsp
    xor eax, eax
    call PLT.snprintf
    mov byte [r14 + VAR_KIND], FSC_VK_LOCAL
    mov al, [r12 + STC_FTYPE + r13]
    mov [r14 + VAR_TYPE], al
    xor r15d, r15d
.fr_lp:
    movzx eax, byte [r14 + VAR_TYPE]
    cmp r15d, eax
    jge .f_st
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAR_REGS + r15], al
    inc r15d
    jmp .fr_lp
.f_st:
    mov [rsp + 32 + r13 * 8], r14
    inc r13d
    jmp .flp
.c_eq:
    cmp dword [rbx + CTX_TOK], FT_EQ
    jne .c_semi
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_semi
    lea rdi, [rbx + CTX_ID]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jnz .c_semi
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .ilp0
    mov rdi, rbx
    call PLT.fsc_lex_next
.ilp0:
    xor r13d, r13d              ; f = 0
.ilp:
    movzx eax, byte [r12 + STC_NFIELDS]
    cmp r13d, eax
    jge .i_rp
    cmp dword [rbx + CTX_TOK], FT_RPAR
    je .i_rp
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 128], eax
    lea rdi, [rsp + 96]
    mov rsi, rbx
    call PLT.fsc_parse_expr
    mov r14, [rsp + 32 + r13 * 8]
    xor r15d, r15d
.im_lp:
    movzx eax, byte [r14 + VAR_TYPE]
    cmp r15d, eax
    jge .im_dn
    xor ecx, ecx
    cmp byte [rsp + 96 + VAL_TYPE], 1
    cmovne ecx, r15d
    mov rdi, rbx
    mov rsi, OP_MOV
    movzx edx, byte [r14 + VAR_REGS + r15]
    movzx ecx, byte [rsp + 96 + VAL_R + rcx]
    call se_ds26
    inc r15d
    jmp .im_lp
.im_dn:
    mov eax, [rsp + 128]
    mov [rbx + CTX_NEXTR], eax
    cmp dword [rbx + CTX_TOK], FT_COMMA
    jne .i_nx
    mov rdi, rbx
    call PLT.fsc_lex_next
.i_nx:
    inc r13d
    jmp .ilp
.i_rp:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .c_semi
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .ok
    mov rdi, rbx
    call PLT.fsc_lex_next
.ok:
    xor eax, eax
    jmp .ret
.e51:
    mov dword [rbx + CTX_ERR], -51
    mov eax, -1
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_decl_struct_var


include 'fermi_glsl_v5_lang_p2_s2.inc'

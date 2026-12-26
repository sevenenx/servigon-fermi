; fermi_glsl_expr_p4_s2.inc (continuation of fermi_glsl_expr_p4.inc)
    ; Local array lookup
    mov rdi, r12
    call PLT.fsc_lex_next
    xor eax, eax
    cmp dword [r12 + CTX_TOK], FT_NUM
    sete al
    mov [rsp + 548], eax        ; is_c
    cvttss2si eax, dword [r12 + CTX_NUM]
    mov [rsp + 552], eax        ; ci
    lea rdi, [rsp + 520]
    mov rsi, r12
    call fsc_parse_expr
    cmp dword [r12 + CTX_TOK], FT_RBRK
    jne .la_lk
    mov rdi, r12
    call PLT.fsc_lex_next
.la_lk:
    xor r8d, r8d
    cmp dword [rsp + 548], 0
    cmovne r8d, [rsp + 552]
    lea rdi, [rsp + 488]
    mov esi, 32
    lea rdx, [k_fmt_arr]
    mov rcx, rsp
    xor eax, eax
    call PLT.snprintf
    mov rdi, r12
    lea rsi, [rsp + 488]
    call PLT.fsc_find_var
    mov r13, rax
    test r13, r13
    jz .e22
    movzx ecx, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], cl
    cmp dword [rsp + 548], 0
    je .la_dyn
    xor edx, edx
.lac_lp:
    cmp edx, ecx
    jge .done
    mov al, [r13 + VAR_REGS + rdx]
    mov [rbx + VAL_R + rdx], al
    inc edx
    jmp .lac_lp
.la_dyn:
    xor r14d, r14d
.lad_i:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r14d, eax
    jge .lad_k0
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r14], al
    mov rdi, r12
    mov rsi, OP_MOV
    mov edx, eax
    movzx ecx, byte [r13 + VAR_REGS + r14]
    call se_ds26
    inc r14d
    jmp .lad_i
.lad_k0:
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov r14d, eax               ; kv
    mov r15d, 1                 ; k = 1
.lad_klp:
    cmp r15d, 16
    jge .done
    lea rdi, [rsp + 488]
    mov esi, 32
    lea rdx, [k_fmt_arr]
    mov rcx, rsp
    mov r8d, r15d
    xor eax, eax
    call PLT.snprintf
    mov rdi, r12
    lea rsi, [rsp + 488]
    call PLT.fsc_find_var
    mov r13, rax
    test r13, r13
    jz .done
    cvtsi2ss xmm0, r15d
    movd edx, xmm0
    mov rdi, r12
    mov esi, r14d
    call se_mov32i
    mov rdi, r12
    mov rsi, OP_FSETP
    mov edx, 2
    xor ecx, ecx
    movzx r8d, byte [rsp + 520 + VAL_R]
    mov r9d, r14d
    call se_setp
    xor ecx, ecx
    mov [rsp + 556], ecx
.lad_sel:
    mov ecx, [rsp + 556]
    movzx eax, byte [r13 + VAR_TYPE]
    cmp ecx, eax
    jge .lad_knx
    mov rdi, r12
    mov rsi, OP_SELP
    movzx edx, byte [rbx + VAL_R + rcx]
    movzx r8d, byte [rbx + VAL_R + rcx]
    movzx ecx, byte [r13 + VAR_REGS + rcx]
    xor r9d, r9d
    call se_dabc
    inc dword [rsp + 556]
    jmp .lad_sel
.lad_knx:
    inc r15d
    jmp .lad_klp
.e22:
    mov dword [r12 + CTX_ERR], -22
    mov rdi, rbx
    mov rsi, r12
    xor edx, edx
    call ex_make_const
    jmp .done
.have_v:
    movzx eax, byte [r13 + VAR_KIND]
    cmp eax, FSC_VK_SSBO
    jne .c_uarr
    cmp dword [r12 + CTX_TOK], FT_LBRK
    jne .c_uarr
    mov rdi, r12
    call PLT.fsc_lex_next
    lea rdi, [rsp + 520]
    mov rsi, r12
    call fsc_parse_expr
    cmp dword [r12 + CTX_TOK], FT_RBRK
    jne .do_ssbo
    mov rdi, r12
    call PLT.fsc_lex_next
.do_ssbo:
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    lea rcx, [rsp + 520]
    call ex_load_ssbo_elem
    jmp .done
.c_uarr:
    cmp eax, FSC_VK_UNIF
    jne .c_samp
    cmp byte [r13 + VAR_ARRLEN], 0
    je .do_unif
    cmp dword [r12 + CTX_TOK], FT_LBRK
    jne .do_unif
    mov rdi, r12
    call PLT.fsc_lex_next
    xor eax, eax
    cmp dword [r12 + CTX_TOK], FT_NUM
    sete al
    mov [rsp + 548], eax
    cvttss2si eax, dword [r12 + CTX_NUM]
    mov [rsp + 552], eax
    lea rdi, [rsp + 520]
    mov rsi, r12
    call fsc_parse_expr
    cmp dword [r12 + CTX_TOK], FT_RBRK
    jne .ua_go
    mov rdi, r12
    call PLT.fsc_lex_next
.ua_go:
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov ecx, [rsp + 548]
    mov r8d, [rsp + 552]
    lea r9, [rsp + 520]
    call ex_load_unif_arr
    jmp .done
.c_samp:
    cmp eax, FSC_VK_SAMP
    jne .do_local
    mov al, [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], al
    mov ax, [r13 + VAR_SLOT]
    mov [rbx + VAL_CBOFF], ax
    jmp .done

include 'fermi_glsl_expr_p4_s3.inc'

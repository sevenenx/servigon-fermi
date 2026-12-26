; =============================================================================
; fermi_glsl_expr_p3.inc - ex_parse_primary (part 1: num, paren, calls, builtins)
; =============================================================================

; void ex_parse_primary(fsc_val_t *out=rdi, fsc_glsl_ctx_t *c=rsi)
plfunc ex_parse_primary
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 568B (odd 5 pushes => 568 % 16 == 8 -> aligned!):
    ; [rsp+0..63]    = name[64]
    ; [rsp+64..231]  = args[6] (168B)
    ; [rsp+232..423] = an[6][32] (192B)
    ; [rsp+424..487] = sid[64]
    ; [rsp+488..519] = fn/an_tmp[32]
    ; [rsp+520..547] = iv (fsc_val_t, 28B)
    ; [rsp+548] = na/is_c, [rsp+552] = ci/st, [rsp+560] = sp
    sub rsp, 568
    mov rbx, rdi                ; out
    mov r12, rsi                ; c
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    mov eax, [r12 + CTX_TOK]
    cmp eax, FT_NUM
    jne .c_lpar
    mov r13d, [r12 + CTX_NUM]
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, r12
    mov edx, r13d
    call ex_make_const
    jmp .done
.c_lpar:
    cmp eax, FT_LPAR
    jne .c_id
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, r12
    call fsc_parse_expr
    cmp dword [r12 + CTX_TOK], FT_RPAR
    jne .e20
    mov rdi, r12
    call PLT.fsc_lex_next
    jmp .done
.e20:
    mov dword [r12 + CTX_ERR], -20
    jmp .done
.c_id:
    cmp eax, FT_ID
    je .got_id
    mov dword [r12 + CTX_ERR], -23
    mov rdi, rbx
    mov rsi, r12
    xor edx, edx
    call ex_make_const
    jmp .done
.got_id:
    mov rdi, rsp
    lea rsi, [r12 + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, r12
    call PLT.fsc_lex_next
    cmp dword [r12 + CTX_TOK], FT_LPAR
    jne .not_call
    mov rdi, r12
    call PLT.fsc_lex_next
    lea rdi, [rsp + 232]
    xor esi, esi
    mov edx, 192
    call PLT.memset
    xor r13d, r13d              ; na = 0
    cmp dword [r12 + CTX_TOK], FT_RPAR
    je .call_end
.arg_lp:
    cmp r13d, 6
    jge .call_end
    cmp dword [r12 + CTX_ERR], 0
    jne .call_end
    cmp dword [r12 + CTX_TOK], FT_ID
    jne .arg_ex
    mov eax, r13d
    shl eax, 5
    lea rdi, [rsp + 232 + rax]
    lea rsi, [r12 + CTX_ID]
    xor ecx, ecx
.ac_lp:
    cmp ecx, 31
    jae .ac_z
    mov dl, [rsi + rcx]
    mov [rdi + rcx], dl
    test dl, dl
    jz .arg_ex
    inc ecx
    jmp .ac_lp
.ac_z:
    mov byte [rdi + 31], 0
.arg_ex:
    imul rax, r13, SZ_VAL
    lea rdi, [rsp + 64 + rax]
    mov rsi, r12
    call fsc_parse_expr
    inc r13d
    cmp dword [r12 + CTX_TOK], FT_COMMA
    jne .call_end
    mov rdi, r12
    call PLT.fsc_lex_next
    jmp .arg_lp
.call_end:
    cmp dword [r12 + CTX_TOK], FT_RPAR
    jne .e21
    mov rdi, r12
    call PLT.fsc_lex_next
    jmp .chk_ctor
.e21:
    mov dword [r12 + CTX_ERR], -21
.chk_ctor:
    mov rdi, rsp
    call PLT.fsc_parse_type
    mov r14d, eax               ; ty
    cmp r14d, 1
    jb .chk_mat
    cmp r14d, 4
    ja .chk_mat
    mov [rbx + VAL_TYPE], r14b
    cmp r13d, 1
    jne .v_pack
    cmp byte [rsp + 64 + VAL_TYPE], 1
    jne .v_pack
    mov al, [rsp + 64 + VAL_R]
    xor ecx, ecx
.vb_lp:
    cmp ecx, r14d
    jge .done
    mov [rbx + VAL_R + rcx], al
    inc ecx
    jmp .vb_lp
.v_pack:
    xor ecx, ecx                ; k = 0
    xor r15d, r15d              ; a = 0
.vp_a:
    cmp r15d, r13d
    jge .vp_pad
    cmp ecx, r14d
    jge .vp_pad
    imul rax, r15, SZ_VAL
    lea r11, [rsp + 64 + rax]
    movzx edx, byte [r11 + VAL_TYPE]
    xor r8d, r8d                ; j = 0
.vp_j:
    cmp r8d, edx
    jge .vp_anx
    cmp ecx, r14d
    jge .vp_pad
    mov r9b, [r11 + VAL_R + r8]
    mov [rbx + VAL_R + rcx], r9b
    inc ecx
    inc r8d
    jmp .vp_j
.vp_anx:
    inc r15d
    jmp .vp_a
.vp_pad:
    cmp ecx, r14d
    jge .done
    mov byte [rbx + VAL_R + rcx], FSC_RZ
    inc ecx
    jmp .vp_pad
.chk_mat:
    cmp r14d, FSC_TY_MAT2
    je .m_ctor
    cmp r14d, FSC_TY_MAT3
    je .m_ctor
    cmp r14d, FSC_TY_MAT4
    jne .do_fn

include 'fermi_glsl_expr_p3_s2.inc'

; =============================================================================
; fermi_glsl_stmt_p2.inc - fsc_parse_stmt (part 1: block, cfg, decls)
; =============================================================================

; void fsc_parse_stmt(fsc_glsl_ctx_t *c=rdi)
pfunc fsc_parse_stmt
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 568B (odd 5 pushes -> 568%16==8):
    ; [rsp+0..63]    = name[64] / vname[32]
    ; [rsp+64..231]  = args[6] (168B) / [rsp+64..91]=rv/rhs (28B)
    ; [rsp+232..423] = an[6][32] (192B)
    ; [rsp+424..451] = dummy (28B)
    ; [rsp+456..463] = mask[8]
    ; [rsp+464..527] = lookup[64] / sf[32]
    ; [rsp+528]=ty/arr_idx, [rsp+532]=nreg/op, [rsp+536]=save_r, [rsp+540]=alen/sv
    sub rsp, 568
    mov rbx, rdi
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_SEMI
    jne .c_blk
    call PLT.fsc_lex_next
    jmp .done
.c_blk:
    cmp eax, FT_LBRC
    jne .c_cfg
    call PLT.fsc_lex_next
    mov eax, [rbx + CTX_NVARS]
    mov [rsp + 540], eax
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 536], eax
.blk_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .blk_end
    cmp eax, FT_EOF
    je .blk_end
    cmp dword [rbx + CTX_ERR], 0
    jne .blk_end
    mov rdi, rbx
    call fsc_parse_stmt
    jmp .blk_lp
.blk_end:
    mov eax, [rsp + 540]
    mov [rbx + CTX_NVARS], eax
    mov eax, [rsp + 536]
    mov [rbx + CTX_NEXTR], eax
    cmp dword [rbx + CTX_TOK], FT_RBRC
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done
.c_cfg:
    mov rdi, rbx
    call PLT.fsc_parse_cfg_stmt
    test eax, eax
    jnz .done
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_decl
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_st_const]
    call PLT.strcmp
    test eax, eax
    jnz .c_stc
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_stc:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_decl
    mov rdi, rbx
    lea rsi, [rbx + CTX_ID]
    call PLT.fsc_v5_find_struct
    test eax, eax
    js .c_decl
    mov rdi, rbx
    mov esi, eax
    call PLT.fsc_v5_decl_struct_var
    jmp .done
.c_decl:
    xor eax, eax
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .not_ty
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
.not_ty:
    mov [rsp + 528], eax        ; ty
    cmp eax, FSC_TY_MAT2
    je .is_decl
    cmp eax, 1
    jb .c_idstmt
    cmp eax, 4
    ja .c_idstmt
.is_decl:
    mov ecx, 4
    cmp eax, FSC_TY_MAT2
    cmovne ecx, eax
    mov [rsp + 532], ecx        ; nreg
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .e30
    cmp dword [rbx + CTX_NVARS], FSC_MAX_VARS
    jae .e30
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 31
    call st_cpy_lim
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .decl_s
    ; Local array decl
    mov rdi, rbx
    call PLT.fsc_lex_next
    cvttss2si eax, dword [rbx + CTX_NUM]
    mov [rsp + 540], eax        ; alen
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_RBRK
    jne .la_init
    mov rdi, rbx
    call PLT.fsc_lex_next
.la_init:
    xor r12d, r12d              ; k = 0
.la_lp:
    cmp r12d, [rsp + 540]
    jge .la_semi
    cmp r12d, 16
    jge .la_semi
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .la_semi
    imul r13, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea r13, [rbx + CTX_VARS + r13] ; av
    mov rdi, r13
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    mov rdi, r13
    mov esi, 32
    lea rdx, [k_st_fmt_arr]
    mov rcx, rsp
    mov r8d, r12d
    xor eax, eax
    call PLT.snprintf
    mov byte [r13 + VAR_KIND], FSC_VK_LOCAL
    mov al, [rsp + 528]
    mov [r13 + VAR_TYPE], al
    xor r14d, r14d
.la_r:
    cmp r14d, [rsp + 532]
    jge .la_knx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r13 + VAR_REGS + r14], al
    inc r14d
    jmp .la_r
.la_knx:
    inc r12d
    jmp .la_lp
.la_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done

include 'fermi_glsl_stmt_p2_s2.inc'

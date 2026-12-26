; =============================================================================
; fermi_glsl_lex_p5.inc - fsc_parse_globals (part 1)
; =============================================================================

; int fsc_parse_globals(fsc_glsl_ctx_t *c=rdi)
pfunc fsc_parse_globals
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame (136B, odd 5 pushes => 136 % 16 == 8 -> aligned!):
    ; [rsp+0..63]=fnm[64], [rsp+64..105]=v(42B), [rsp+108]=loc, [rsp+112]=bind
    ; [rsp+116]=n_samps, [rsp+120]=kind, [rsp+124]=ty, [rsp+128]=alen
    sub rsp, 136
    mov rbx, rdi
    mov r12, [rbx + CTX_OUT]
    mov dword [rsp + 116], 0    ; n_samps = 0
.lp:
    cmp dword [rbx + CTX_TOK], FT_EOF
    je .ok
    cmp dword [rbx + CTX_ERR], 0
    jne .ok
    mov dword [rsp + 108], -1   ; loc = -1
    mov dword [rsp + 112], -1   ; bind = -1
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_st
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_layout]
    call PLT.strcmp
    test eax, eax
    jnz .chk_st
    mov rdi, rbx
    lea rsi, [rsp + 108]
    lea rdx, [rsp + 112]
    call lex_parse_layout
.chk_st:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_pr
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_struct]
    call PLT.strcmp
    test eax, eax
    jnz .chk_pr
    mov rdi, rbx
    call PLT.fsc_v5_parse_struct
    test eax, eax
    jnz .err
    jmp .lp
.chk_pr:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_vd
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_precision]
    call PLT.strcmp
    test eax, eax
    jnz .chk_vd
.pr_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_SEMI
    je .pr_s
    cmp eax, FT_EOF
    je .lp
    mov rdi, rbx
    call fsc_lex_next
    jmp .pr_lp
.pr_s:
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp
.chk_vd:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_fty
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_void]
    call PLT.strcmp
    test eax, eax
    jnz .chk_fty
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .vd_fn
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_main]
    call PLT.strcmp
    test eax, eax
    jz .ok
.vd_fn:
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .ok
    mov rdi, rbx
    xor esi, esi
    mov rdx, rsp
    call PLT.fsc_v5_parse_fn_def
    jmp .lp
.chk_fty:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_qual
    lea rdi, [rbx + CTX_ID]
    call fsc_parse_type
    test eax, eax
    jz .chk_qual
    mov r13d, eax               ; fty
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .lp
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .lp
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    call PLT.fsc_v5_parse_fn_def
    jmp .lp
.chk_qual:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .skip_tok
    ; attribute or (VP && in) -> ATTR
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_attribute]
    call PLT.strcmp
    test eax, eax
    jz .is_attr
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_VP
    jne .chk_unif
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_in]
    call PLT.strcmp
    test eax, eax
    jnz .chk_unif
.is_attr:
    mov dword [rsp + 120], FSC_VK_ATTR
    jmp .got_kind
.chk_unif:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_uniform]
    call PLT.strcmp
    test eax, eax
    jnz .chk_vary
    mov dword [rsp + 120], FSC_VK_UNIF
    jmp .got_kind
.chk_vary:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_varying]
    call PLT.strcmp
    test eax, eax
    jz .is_vary
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_VP
    jne .chk_fpin
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_out]
    call PLT.strcmp
    test eax, eax
    jz .is_vary
.chk_fpin:
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_FP
    jne .chk_fpout
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_in]
    call PLT.strcmp
    test eax, eax
    jz .is_vary
.chk_fpout:
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_FP
    jne .skip_tok
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_out]
    call PLT.strcmp
    test eax, eax
    jnz .skip_tok
    mov dword [rsp + 120], FSC_VK_OUT
    jmp .got_kind
.is_vary:
    mov dword [rsp + 120], FSC_VK_VARY
    jmp .got_kind
.skip_tok:
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp

include 'fermi_glsl_lex_p6.inc'

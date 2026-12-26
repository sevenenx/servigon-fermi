; =============================================================================
; fermi_glsl_lex_p6.inc - fsc_parse_globals (part 2a: decls & UBO)
; =============================================================================

.got_kind:
    mov rdi, rbx
    call fsc_lex_next
    mov rdi, rbx
    call lex_skip_qual
    xor eax, eax
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_ubo
    lea rdi, [rbx + CTX_ID]
    call fsc_parse_type
.chk_ubo:
    mov [rsp + 124], eax
    cmp dword [rsp + 120], FSC_VK_UNIF
    jne .chk_ty
    test eax, eax
    jnz .chk_ty
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .chk_ty
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LBRC
    jne .err3
    mov esi, [rsp + 112]
    test esi, esi
    jns .ubo_b
    mov esi, 1
.ubo_b:
    mov rdi, rbx
    call lex_parse_ubo
    jmp .lp
.chk_ty:
    cmp dword [rsp + 124], 0
    je .err3
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .err3
    lea rdi, [rsp + 64]
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    lea rdi, [rsp + 64]
    lea rsi, [rbx + CTX_ID]
    call lex_cpy31
    mov eax, [rsp + 124]
    mov ecx, [rsp + 120]
    cmp eax, FSC_TY_SAMP2D
    jb .k_ok
    mov ecx, FSC_VK_SAMP
.k_ok:
    mov [rsp + 64 + VAR_KIND], cl
    mov [rsp + 64 + VAR_TYPE], al
    mov rdi, rbx
    call fsc_lex_next
    mov dword [rsp + 128], 1
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .no_arr
    mov rdi, rbx
    call fsc_lex_next
    cvttss2si eax, dword [rbx + CTX_NUM]
    mov [rsp + 128], eax
    mov [rsp + 64 + VAR_ARRLEN], al
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_RBRK
    jne .no_arr
    mov rdi, rbx
    call fsc_lex_next
.no_arr:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .reg_v
    mov rdi, rbx
    call fsc_lex_next
.reg_v:
    movzx eax, byte [rsp + 64 + VAR_KIND]
    cmp eax, FSC_VK_ATTR
    je .do_attr
    cmp eax, FSC_VK_SAMP
    je .do_samp
    cmp eax, FSC_VK_UNIF
    je .do_unif
    cmp eax, FSC_VK_VARY
    je .do_vary
    cmp eax, FSC_VK_OUT
    je .do_out
    jmp .push_v
.do_attr:
    mov eax, [r12 + PR_NATTRS]
    cmp eax, 8
    jae .push_v
    mov ecx, [rsp + 108]
    test ecx, ecx
    jns .at_s
    mov ecx, eax
.at_s:
    mov [rsp + 64 + VAR_SLOT], cx
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NATTRS], eax
    lea rdi, [r12 + PR_ATTRS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    jmp .push_v
.do_samp:
    mov eax, [r12 + PR_NUNIFS]
    cmp eax, 32
    jae .push_v
    mov ecx, [rsp + 112]
    test ecx, ecx
    jns .sm_s
    mov ecx, [rsp + 116]
    inc dword [rsp + 116]
.sm_s:
    mov [rsp + 64 + VAR_SLOT], cx
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NUNIFS], eax
    lea rdi, [r12 + PR_UNIFS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    jmp .push_v

include 'fermi_glsl_lex_p6b.inc'

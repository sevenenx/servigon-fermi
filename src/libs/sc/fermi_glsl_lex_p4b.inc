; =============================================================================
; fermi_glsl_lex_p4b.inc - lex_parse_ubo
; =============================================================================

; void lex_parse_ubo(fsc_glsl_ctx_t *c=rdi, uint8_t bank=sil)
plfunc lex_parse_ubo
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [rsp] = fsc_var_t v (42B), [rsp+48] = ty
    mov rbx, rdi
    movzx r12d, sil
    mov r13, [rbx + CTX_OUT]
    xor r14d, r14d
    call fsc_lex_next
.lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .after
    cmp eax, FT_EOF
    je .after
    cmp dword [rbx + CTX_ERR], 0
    jne .after
    mov rdi, rbx
    call lex_skip_qual
    xor eax, eax
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .no_ty
    lea rdi, [rbx + CTX_ID]
    call fsc_parse_type
.no_ty:
    test eax, eax
    jnz .got_ty
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp
.got_ty:
    mov [rsp + 48], eax
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .after
    mov rdi, rsp
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    call lex_cpy31
    mov byte [rsp + VAR_KIND], FSC_VK_UNIF
    mov eax, [rsp + 48]
    mov [rsp + VAR_TYPE], al
    mov [rsp + VAR_BANK], r12b
    mov rdi, rbx
    call fsc_lex_next
    mov r15d, 1
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .no_arr
    mov rdi, rbx
    call fsc_lex_next
    cvttss2si r15d, dword [rbx + CTX_NUM]
    mov [rsp + VAR_ARRLEN], r15b
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_RBRK
    jne .no_arr
    mov rdi, rbx
    call fsc_lex_next
.no_arr:
    mov edi, [rsp + 48]
    call lex_ty_nfl
    mov ecx, 16
    cmp eax, 4
    jae .al_ok
    cmp r15d, 1
    ja .al_ok
    mov ecx, 8
    cmp eax, 2
    je .al_ok
    mov ecx, 4
.al_ok:
    lea edx, [rcx - 1]
    add r14d, edx
    not edx
    and r14d, edx
    mov [rsp + VAR_SLOT], r14w
    lea edx, [rax * 4]
    cmp r15d, 1
    jbe .es_ok
    cmp eax, 4
    jae .es_ok
    mov edx, 16
.es_ok:
    imul edx, r15d
    add r14d, edx
    mov eax, [r13 + PR_NUNIFS]
    cmp eax, 32
    jae .add_v
    imul rcx, rax, SZ_VAR
    inc eax
    mov [r13 + PR_NUNIFS], eax
    lea rdi, [r13 + PR_UNIFS + rcx]
    mov rsi, rsp
    mov rcx, SZ_VAR
    rep movsb
.add_v:
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .chk_semi
    imul rcx, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea rdi, [rbx + CTX_VARS + rcx]
    mov rsi, rsp
    mov rcx, SZ_VAR
    rep movsb
.chk_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .lp
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp
.after:
    cmp dword [rbx + CTX_TOK], FT_RBRC
    jne .a2
    mov rdi, rbx
    call fsc_lex_next
.a2:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .a3
    mov rdi, rbx
    call fsc_lex_next
.a3:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call fsc_lex_next
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc lex_parse_ubo

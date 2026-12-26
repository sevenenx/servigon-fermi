; =============================================================================
; fermi_glsl_lex_p4.inc - lex_parse_layout
; =============================================================================

; void lex_parse_layout(fsc_glsl_ctx_t *c=rdi, int *loc=rsi, int *bind=rdx)
plfunc lex_parse_layout
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .done
    mov rdi, rbx
    call fsc_lex_next
.lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RPAR
    je .end_lp
    cmp eax, FT_EOF
    je .done
    cmp eax, FT_ID
    jne .nxt
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_location]
    call PLT.strcmp
    test eax, eax
    jz .hit
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_s_binding]
    call PLT.strcmp
    test eax, eax
    jnz .nxt
.hit:
    xor r14d, r14d
    cmp byte [rbx + CTX_ID], 'b'
    sete r14b
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_EQ
    jne .nxt
    mov rdi, rbx
    call fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_NUM
    jne .nxt
    cvttss2si eax, dword [rbx + CTX_NUM]
    test r14d, r14d
    jnz .set_b
    mov [r12], eax
    jmp .nxt
.set_b:
    mov [r13], eax
.nxt:
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp
.end_lp:
    mov rdi, rbx
    call fsc_lex_next
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc lex_parse_layout

include 'fermi_glsl_lex_p4b.inc'
include 'fermi_glsl_lex_p5.inc'

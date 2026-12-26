; =============================================================================
; fermi_glsl_expr_p7.inc - mul, add, bit, fsc_parse_cond_expr, fsc_parse_expr
; =============================================================================

; void ex_parse_mul(out=rdi, c=rsi)
plfunc ex_parse_mul
    push rbx
    push r12
    push r13
    sub rsp, 72                 ; [rsp]=rhs(28B), [rsp+32]=tmp(28B)
    mov rbx, rdi
    mov r12, rsi
    call ex_parse_unary
.lp:
    cmp dword [r12 + CTX_ERR], 0
    jne .done
    mov r13d, [r12 + CTX_TOK]
    cmp r13d, FT_MUL
    je .go
    cmp r13d, FT_DIV
    je .go
    cmp r13d, FT_MOD
    jne .done
.go:
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rsp
    mov rsi, r12
    call ex_parse_unary
    lea rdi, [rsp + 32]
    mov rsi, r12
    mov edx, r13d
    mov rcx, rbx
    mov r8, rsp
    call ex_binop
    mov rdi, rbx
    lea rsi, [rsp + 32]
    mov rcx, SZ_VAL
    rep movsb
    jmp .lp
.done:
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_mul

; void ex_parse_add(out=rdi, c=rsi)
plfunc ex_parse_add
    push rbx
    push r12
    push r13
    sub rsp, 72
    mov rbx, rdi
    mov r12, rsi
    call ex_parse_mul
.lp:
    cmp dword [r12 + CTX_ERR], 0
    jne .done
    mov r13d, [r12 + CTX_TOK]
    cmp r13d, FT_ADD
    je .go
    cmp r13d, FT_SUB
    jne .done
.go:
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rsp
    mov rsi, r12
    call ex_parse_mul
    lea rdi, [rsp + 32]
    mov rsi, r12
    mov edx, r13d
    mov rcx, rbx
    mov r8, rsp
    call ex_binop
    mov rdi, rbx
    lea rsi, [rsp + 32]
    mov rcx, SZ_VAL
    rep movsb
    jmp .lp
.done:
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_add

; void ex_parse_bit(out=rdi, c=rsi)
plfunc ex_parse_bit
    push rbx
    push r12
    push r13
    sub rsp, 72
    mov rbx, rdi
    mov r12, rsi
    call ex_parse_add
.lp:
    cmp dword [r12 + CTX_ERR], 0
    jne .done
    mov r13d, [r12 + CTX_TOK]
    cmp r13d, FT_BAND
    je .go
    cmp r13d, FT_BOR
    je .go
    cmp r13d, FT_BXOR
    jne .done
.go:
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rsp
    mov rsi, r12
    call ex_parse_add
    lea rdi, [rsp + 32]
    mov rsi, r12
    mov edx, r13d
    mov rcx, rbx
    mov r8, rsp
    call ex_binop
    mov rdi, rbx
    lea rsi, [rsp + 32]
    mov rcx, SZ_VAL
    rep movsb
    jmp .lp
.done:
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_bit

; fsc_val_t fsc_parse_cond_expr(sret=rdi, c=rsi) -> returns rdi in rax
pfunc fsc_parse_cond_expr
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 96                 ; [rsp]=b(28B), [rsp+32]=vt(28B), [rsp+64]=vf(28B)
    mov rbx, rdi                ; sret out (also holds a)
    mov r12, rsi                ; c
    call ex_parse_bit
    mov eax, [r12 + CTX_TOK]
    mov r13d, 1
    cmp eax, FT_LT
    je .cmp
    mov r13d, 2
    cmp eax, FT_EQEQ
    je .cmp
    mov r13d, 3
    cmp eax, FT_LE
    je .cmp
    mov r13d, 4
    cmp eax, FT_GT
    je .cmp
    mov r13d, 5
    cmp eax, FT_NEQ
    je .cmp
    mov r13d, 6
    cmp eax, FT_GE
    jne .ret_a

include 'fermi_glsl_expr_p7_s2.inc'

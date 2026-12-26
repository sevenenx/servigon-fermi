; =============================================================================
; fermi_glsl_expr_p5.inc - ex_parse_postfix, ex_parse_unary, ex_mat_mul_vec,
;                          ex_binop
; =============================================================================

; void ex_parse_postfix(out=rdi, c=rsi)
plfunc ex_parse_postfix
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 32                 ; [rsp]=fsc_val_t s (28B)
    mov rbx, rdi
    mov r12, rsi
    call ex_parse_primary
.lp:
    cmp dword [r12 + CTX_TOK], FT_DOT
    jne .done
    cmp dword [r12 + CTX_ERR], 0
    jne .done
    mov rdi, r12
    call PLT.fsc_lex_next
    cmp dword [r12 + CTX_TOK], FT_ID
    jne .e24
    mov rdi, rsp
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    lea rdi, [r12 + CTX_ID]
    call PLT.strlen
    mov r13, rax                ; len
    test r13, r13
    jz .e24
    cmp r13, 4
    ja .e24
    mov [rsp + VAL_TYPE], r13b
    xor r14d, r14d
.slp:
    cmp r14, r13
    jae .scopy
    movzx edi, byte [r12 + CTX_ID + r14]
    call ex_swiz_idx
    test eax, eax
    js .bad_sw
    movzx ecx, byte [rbx + VAL_TYPE]
    cmp eax, ecx
    jl .sw_ok
.bad_sw:
    mov dword [r12 + CTX_ERR], -24
    xor eax, eax
.sw_ok:
    mov dl, [rbx + VAL_R + rax]
    mov [rsp + VAL_R + r14], dl
    inc r14
    jmp .slp
.scopy:
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, rsp
    mov rcx, SZ_VAL
    rep movsb
    jmp .lp
.e24:
    mov dword [r12 + CTX_ERR], -24
.done:
    add rsp, 32
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_postfix

; void ex_parse_unary(out=rdi, c=rsi)
plfunc ex_parse_unary
    push rbx
    push r12
    push r13
    sub rsp, 40                 ; [rsp]=v (28B)
    mov rbx, rdi
    mov r12, rsi
    mov eax, [r12 + CTX_TOK]
    cmp eax, FT_SUB
    jne .c_add
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rsp
    mov rsi, r12
    call ex_parse_unary
    mov rdi, rbx
    mov rsi, rsp
    mov rcx, SZ_VAL
    rep movsb
    xor r13d, r13d
.nlp:
    movzx eax, byte [rsp + VAL_TYPE]
    cmp r13d, eax
    jge .done
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r13], al
    mov rdi, r12
    mov rsi, OP_FNEG
    mov edx, eax
    movzx ecx, byte [rsp + VAL_R + r13]
    xor r8d, r8d
    call se_dab
    inc r13d
    jmp .nlp
.c_add:
    cmp eax, FT_ADD
    jne .pf
    mov rdi, r12
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, r12
    call ex_parse_unary
    jmp .done
.pf:
    mov rdi, rbx
    mov rsi, r12
    call ex_parse_postfix
.done:
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_parse_unary

; void ex_mat_mul_vec(out=rdi, c=rsi, m=rdx, v=rcx)
plfunc ex_mat_mul_vec
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=dim, [rsp+4]=t, [rsp+8]=row, [rsp+12]=acc, [rsp+16]=rb
    mov rbx, rdi                ; out
    mov r12, rsi                ; c
    mov r13, rdx                ; m
    mov r14, rcx                ; v
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    mov eax, 4
    cmp byte [r13 + VAL_TYPE], FSC_TY_MAT4
    je .dm
    mov eax, 3
    cmp byte [r13 + VAL_TYPE], FSC_TY_MAT3
    je .dm
    mov eax, 2
.dm:
    mov [rsp], eax
    mov [rbx + VAL_TYPE], al
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; t
    mov dword [rsp + 8], 0      ; row = 0
.rlp:
    mov eax, [rsp + 8]
    cmp eax, [rsp]
    jge .done
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax         ; acc
    cmp byte [r13 + VAL_ISMAT], 2
    jne .cb_m
    mov eax, [rsp + 8]
    imul eax, [rsp]
    mov rdi, r12
    mov rsi, OP_FMUL
    mov edx, [rsp + 12]
    movzx ecx, byte [r13 + VAL_MATR + rax]
    movzx r8d, byte [r14 + VAL_R]
    call se_dab
    mov r15d, 1

include 'fermi_glsl_expr_p5_s2.inc'

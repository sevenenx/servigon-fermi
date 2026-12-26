; =============================================================================
; fermi_glsl_cfg_p3.inc - fsc_parse_cfg_stmt
; =============================================================================

; int fsc_parse_cfg_stmt(fsc_glsl_ctx_t *c=rdi)
pfunc fsc_parse_cfg_stmt
    push rbx
    push r12
    push r13
    sub rsp, 40                 ; [rsp]=fsc_val_t rv (28B)
    mov rbx, rdi
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .ret0
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_if]
    call PLT.strcmp
    test eax, eax
    jnz .c_wh
    mov rdi, rbx
    call cfg_parse_if
    jmp .ret1
.c_wh:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_while]
    call PLT.strcmp
    test eax, eax
    jnz .c_for
    mov rdi, rbx
    call cfg_parse_while
    jmp .ret1
.c_for:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_for]
    call PLT.strcmp
    test eax, eax
    jnz .c_dis
    mov rdi, rbx
    call cfg_parse_for
    jmp .ret1
.c_dis:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_discard]
    call PLT.strcmp
    test eax, eax
    jnz .c_brk
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rax, [rbx + CTX_OUT]
    mov dword [rax + PR_DISCARD], 1
    mov rdi, rbx
    mov rsi, OP_KIL
    call PLT.fsc_emit
    jmp .opt_semi
.c_brk:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_break]
    call PLT.strcmp
    test eax, eax
    jnz .c_cont
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, OP_BRK
    call PLT.fsc_emit
    jmp .opt_semi
.c_cont:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_cont]
    call PLT.strcmp
    test eax, eax
    jnz .c_v5
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov eax, [rbx + CTX_NLOOPS]
    test eax, eax
    jle .opt_semi
    dec eax
    imul rcx, rax, SZ_LOOP
    lea r12, [rbx + CTX_LOOPS + rcx]
    mov edx, [r12 + LP_NCONT]
    cmp edx, 16
    jge .c_bra
    mov rax, [rbx + CTX_NINSNS]
    mov [r12 + LP_CONT + rdx * 8], rax
    inc edx
    mov [r12 + LP_NCONT], edx
.c_bra:
    mov rdi, rbx
    mov rsi, OP_BRA
    call PLT.fsc_emit
    jmp .opt_semi
.c_v5:
    mov rdi, rbx
    call PLT.fsc_v5_parse_do_switch
    test eax, eax
    jnz .ret1
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_ret]
    call PLT.strcmp
    test eax, eax
    jnz .ret0
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_INFN], 0
    je .ret_ep
    cmp dword [rbx + CTX_TOK], FT_SEMI
    je .ret_br
    mov r12d, [rbx + CTX_NEXTR] ; sr
    mov rdi, rsp
    mov rsi, rbx
    call PLT.fsc_parse_expr
    xor r13d, r13d
.rlp:
    movzx eax, byte [rbx + CTX_FNRET + VAL_TYPE]
    cmp r13d, eax
    jge .r_rst
    xor ecx, ecx
    cmp byte [rsp + VAL_TYPE], 1
    cmovne ecx, r13d
    mov rdi, rbx
    mov rsi, OP_MOV
    movzx edx, byte [rbx + CTX_FNRET + VAL_R + r13]
    movzx ecx, byte [rsp + VAL_R + rcx]
    call se_ds26
    inc r13d
    jmp .rlp
.r_rst:
    mov [rbx + CTX_NEXTR], r12d
.ret_br:
    mov eax, [rbx + CTX_NFNRET]
    cmp eax, 8
    jge .rb_e
    mov rcx, [rbx + CTX_NINSNS]
    mov [rbx + CTX_FNPATCH + rax * 8], rcx
    inc eax
    mov [rbx + CTX_NFNRET], eax
.rb_e:
    mov rdi, rbx
    mov rsi, OP_BRA
    call PLT.fsc_emit
    jmp .opt_semi
.ret_ep:
    mov rdi, rbx
    call PLT.fsc_emit_epilogue
.opt_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .ret1
    mov rdi, rbx
    call PLT.fsc_lex_next
.ret1:
    mov eax, 1
    jmp .done
.ret0:
    xor eax, eax
.done:
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_parse_cfg_stmt

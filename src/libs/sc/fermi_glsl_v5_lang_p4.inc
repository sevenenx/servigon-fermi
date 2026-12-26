; =============================================================================
; fermi_glsl_v5_lang_p4.inc - fsc_v5_parse_do_switch
; =============================================================================

; int fsc_v5_parse_do_switch(c=rdi)
pfunc fsc_v5_parse_do_switch
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 72B (odd 5 pushes -> 72%16==8):
    ; [rsp+0..27]=val(28B), [rsp+32]=sr/pbk, [rsp+40]=ssy, [rsp+48]=brf, [rsp+56]=key/is_def
    sub rsp, 72
    mov rbx, rdi
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_do]
    call PLT.strcmp
    test eax, eax
    jnz .c_sw
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_NLOOPS], 8
    jge .e54
    mov r12, [rbx + CTX_NINSNS] ; pbk_idx
    mov rdi, rbx
    mov rsi, OP_PBK
    call PLT.fsc_emit
    mov r13, [rbx + CTX_NINSNS] ; head_idx
    mov eax, [rbx + CTX_NLOOPS]
    imul r14, rax, SZ_LOOP
    inc eax
    mov [rbx + CTX_NLOOPS], eax
    lea r14, [rbx + CTX_LOOPS + r14]
    mov dword [r14 + LP_NCONT], 0
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    mov r15, [rbx + CTX_NINSNS] ; cond_idx
    xor ecx, ecx
.dclp:
    cmp ecx, [r14 + LP_NCONT]
    jge .dcdone
    push rcx
    sub rsp, 8
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [r14 + LP_CONT + rcx * 8]
    mov rdx, r15
    call se_patch_rel
    add rsp, 8
    pop rcx
    inc ecx
    jmp .dclp
.dcdone:
    dec dword [rbx + CTX_NLOOPS]
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .d_lp
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_while]
    call PLT.strcmp
    test eax, eax
    jnz .d_lp
    mov rdi, rbx
    call PLT.fsc_lex_next
.d_lp:
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .d_ex
    mov rdi, rbx
    call PLT.fsc_lex_next
.d_ex:
    mov r14d, [rbx + CTX_NEXTR] ; sr
    mov rdi, rsp
    mov rsi, rbx
    call PLT.fsc_parse_expr
    mov [rbx + CTX_NEXTR], r14d
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .d_s
    mov rdi, rbx
    call PLT.fsc_lex_next
.d_s:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .d_br
    mov rdi, rbx
    call PLT.fsc_lex_next
.d_br:
    mov r14, [rbx + CTX_NINSNS] ; br_idx
    mov rdi, rbx
    mov rsi, OP_BRA_P0
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r14
    mov rdx, r13
    call se_patch_rel
    mov r14, [rbx + CTX_NINSNS] ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r12
    mov rdx, r14
    call se_patch_rel
    jmp .ret1
.e54:
    mov dword [rbx + CTX_ERR], -54
    jmp .ret1
.c_sw:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_switch]
    call PLT.strcmp
    test eax, eax
    jnz .ret0
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .sw_ex
    mov rdi, rbx
    call PLT.fsc_lex_next
.sw_ex:
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 32], eax         ; sr
    mov rdi, rsp
    mov rsi, rbx
    call PLT.fsc_parse_expr
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r12d, eax               ; key
    mov rdi, rbx
    mov rsi, OP_MOV
    mov edx, r12d
    movzx ecx, byte [rsp + VAL_R]
    call se_ds26
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .sw_lb
    mov rdi, rbx
    call PLT.fsc_lex_next
.sw_lb:
    cmp dword [rbx + CTX_TOK], FT_LBRC
    jne .e55
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov r13, [rbx + CTX_NINSNS] ; pbk_idx
    mov rdi, rbx
    mov rsi, OP_PBK
    call PLT.fsc_emit
.sw_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .sw_end
    cmp eax, FT_EOF
    je .sw_end
    cmp dword [rbx + CTX_ERR], 0
    jne .sw_end
    cmp eax, FT_ID
    jne .sw_sk
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_case]
    call PLT.strcmp
    test eax, eax
    jz .sw_cd
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_default]
    call PLT.strcmp
    test eax, eax
    jnz .sw_sk

include 'fermi_glsl_v5_lang_p4_s2.inc'

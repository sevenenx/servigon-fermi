; =============================================================================
; fermi_glsl_cfg_p2.inc - cfg_parse_while & cfg_parse_for
; =============================================================================

; void cfg_parse_while(fsc_glsl_ctx_t *c=rdi)
plfunc cfg_parse_while
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .e42
    cmp dword [rbx + CTX_NLOOPS], 8
    jge .e42
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov r12, [rbx + CTX_NINSNS] ; pbk_idx
    mov rdi, rbx
    mov rsi, OP_PBK
    call PLT.fsc_emit
    mov r13, [rbx + CTX_NINSNS] ; head_idx
    mov r14d, [rbx + CTX_NEXTR]
    mov rdi, rbx
    call cfg_eval_cond_p0
    mov [rbx + CTX_NEXTR], r14d
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .e43
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, OP_BRK_NP0
    call PLT.fsc_emit
    mov eax, [rbx + CTX_NLOOPS]
    imul r14, rax, SZ_LOOP
    inc eax
    mov [rbx + CTX_NLOOPS], eax
    lea r14, [rbx + CTX_LOOPS + r14] ; lp
    mov dword [r14 + LP_NCONT], 0
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    mov r15, [rbx + CTX_NINSNS] ; back_idx
    xor ecx, ecx
.clp:
    cmp ecx, [r14 + LP_NCONT]
    jge .cdone
    push rcx
    sub rsp, 8
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [r14 + LP_CONT + rcx * 8]
    mov rdx, r13
    call se_patch_rel
    add rsp, 8
    pop rcx
    inc ecx
    jmp .clp
.cdone:
    dec dword [rbx + CTX_NLOOPS]
    mov rdi, rbx
    mov rsi, OP_BRA
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r15
    mov rdx, r13
    call se_patch_rel
    mov r15, [rbx + CTX_NINSNS] ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r12
    mov rdx, r15
    call se_patch_rel
    jmp .done
.e42:
    mov dword [rbx + CTX_ERR], -42
    jmp .done
.e43:
    mov dword [rbx + CTX_ERR], -43
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cfg_parse_while

; void cfg_parse_for(fsc_glsl_ctx_t *c=rdi)
plfunc cfg_parse_for
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 168B (odd 5 pushes -> 168%16==8):
    ; [rsp+0..63]=step_id, [rsp+64]=step_p, [rsp+72]=step_tok, [rsp+76]=step_num
    ; [rsp+80..143]=after_id, [rsp+144]=after_p, [rsp+152]=after_tok, [rsp+156]=after_num
    sub rsp, 168
    mov rbx, rdi
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .e44
    cmp dword [rbx + CTX_NLOOPS], 8
    jge .e44
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_SEMI
    je .init_s
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    jmp .do_pbk
.init_s:
    mov rdi, rbx
    call PLT.fsc_lex_next
.do_pbk:
    mov r12, [rbx + CTX_NINSNS] ; pbk_idx
    mov rdi, rbx
    mov rsi, OP_PBK
    call PLT.fsc_emit
    mov r13, [rbx + CTX_NINSNS] ; head_idx
    cmp dword [rbx + CTX_TOK], FT_SEMI
    je .c_semi
    mov r14d, [rbx + CTX_NEXTR]
    mov rdi, rbx
    call cfg_eval_cond_p0
    mov [rbx + CTX_NEXTR], r14d
    mov rdi, rbx
    mov rsi, OP_BRK_NP0
    call PLT.fsc_emit
.c_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .e45
    mov rdi, rbx
    call PLT.fsc_lex_next
    ; Save step token state
    mov rax, [rbx + CTX_P]
    mov [rsp + 64], rax
    mov eax, [rbx + CTX_TOK]
    mov [rsp + 72], eax
    mov eax, [rbx + CTX_NUM]
    mov [rsp + 76], eax
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov r14d, 1                 ; depth = 1
.sk_lp:
    test r14d, r14d
    jle .sk_end
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_EOF
    je .sk_end
    cmp eax, FT_LPAR
    jne .sk_rp
    inc r14d
    jmp .sk_nx
.sk_rp:
    cmp eax, FT_RPAR
    jne .sk_nx
    dec r14d
    jz .sk_end
.sk_nx:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .sk_lp

include 'fermi_glsl_cfg_p2_s2.inc'

; fermi_glsl_v5_lang_p4_s2.inc (continuation of fermi_glsl_v5_lang_p4.inc)
.sw_cd:
    xor r14d, r14d
    cmp byte [rbx + CTX_ID], 'd'
    sete r14b                   ; is_def
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov qword [rsp + 40], 0     ; ssy
    mov qword [rsp + 48], 0     ; brf
    test r14d, r14d
    jnz .sw_col
    mov r15d, [rbx + CTX_NUM]   ; float bits of cv
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 56], eax         ; cr
    mov rdi, rbx
    mov esi, eax
    mov edx, r15d
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 2
    xor ecx, ecx
    mov r8d, r12d
    mov r9d, [rsp + 56]
    call se_setp
    mov rax, [rbx + CTX_NINSNS]
    mov [rsp + 40], rax         ; ssy
    mov rdi, rbx
    mov rsi, OP_SSY
    call PLT.fsc_emit
    mov rax, [rbx + CTX_NINSNS]
    mov [rsp + 48], rax         ; brf
    mov rdi, rbx
    mov rsi, OP_BRA_NP0
    call PLT.fsc_emit
.sw_col:
    cmp dword [rbx + CTX_TOK], FT_COLON
    jne .sw_body
    mov rdi, rbx
    call PLT.fsc_lex_next
.sw_body:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .sw_bdone
    cmp eax, FT_EOF
    je .sw_bdone
    cmp eax, FT_ID
    jne .sw_st
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_case]
    call PLT.strcmp
    test eax, eax
    jz .sw_bdone
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_l_default]
    call PLT.strcmp
    test eax, eax
    jz .sw_bdone
.sw_st:
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    jmp .sw_body
.sw_bdone:
    test r14d, r14d
    jnz .sw_lp
    mov r15, [rbx + CTX_NINSNS] ; ce
    mov rdi, rbx
    mov rsi, OP_NOP_S
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [rsp + 48]
    mov rdx, r15
    call se_patch_rel
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [rsp + 40]
    lea rdx, [r15 + 1]
    call se_patch_rel
    jmp .sw_lp
.sw_sk:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .sw_lp
.sw_end:
    cmp dword [rbx + CTX_TOK], FT_RBRC
    jne .sw_nop
    mov rdi, rbx
    call PLT.fsc_lex_next
.sw_nop:
    mov r15, [rbx + CTX_NINSNS] ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r13
    mov rdx, r15
    call se_patch_rel
    mov eax, [rsp + 32]
    mov [rbx + CTX_NEXTR], eax
    jmp .ret1
.e55:
    mov dword [rbx + CTX_ERR], -55
.ret1:
    mov eax, 1
    jmp .ret
.ret0:
    xor eax, eax
.ret:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_parse_do_switch

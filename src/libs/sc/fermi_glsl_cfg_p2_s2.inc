; fermi_glsl_cfg_p2_s2.inc (continuation of fermi_glsl_cfg_p2.inc)
.sk_end:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .e46
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov eax, [rbx + CTX_NLOOPS]
    imul r14, rax, SZ_LOOP
    inc eax
    mov [rbx + CTX_NLOOPS], eax
    lea r14, [rbx + CTX_LOOPS + r14]
    mov dword [r14 + LP_NCONT], 0
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    mov r15, [rbx + CTX_NINSNS] ; step_idx
    xor ecx, ecx
.fclp:
    cmp ecx, [r14 + LP_NCONT]
    jge .fcdone
    push rcx
    sub rsp, 8
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [r14 + LP_CONT + rcx * 8]
    mov rdx, r15
    call se_patch_rel
    add rsp, 8
    pop rcx
    inc ecx
    jmp .fclp
.fcdone:
    dec dword [rbx + CTX_NLOOPS]
    ; Save after_*
    mov rax, [rbx + CTX_P]
    mov [rsp + 144], rax
    mov eax, [rbx + CTX_TOK]
    mov [rsp + 152], eax
    mov eax, [rbx + CTX_NUM]
    mov [rsp + 156], eax
    lea rdi, [rsp + 80]
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    ; Restore step_*
    mov rax, [rsp + 64]
    mov [rbx + CTX_P], rax
    mov eax, [rsp + 72]
    mov [rbx + CTX_TOK], eax
    mov eax, [rsp + 76]
    mov [rbx + CTX_NUM], eax
    lea rdi, [rbx + CTX_ID]
    mov rsi, rsp
    mov edx, 64
    call PLT.memcpy
    cmp dword [rbx + CTX_TOK], FT_RPAR
    je .rst_af
    mov rdi, rbx
    call PLT.fsc_parse_stmt
.rst_af:
    mov rax, [rsp + 144]
    mov [rbx + CTX_P], rax
    mov eax, [rsp + 152]
    mov [rbx + CTX_TOK], eax
    mov eax, [rsp + 156]
    mov [rbx + CTX_NUM], eax
    lea rdi, [rbx + CTX_ID]
    lea rsi, [rsp + 80]
    mov edx, 64
    call PLT.memcpy
    mov r15, [rbx + CTX_NINSNS] ; back_idx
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
.e44:
    mov dword [rbx + CTX_ERR], -44
    jmp .done
.e45:
    mov dword [rbx + CTX_ERR], -45
    jmp .done
.e46:
    mov dword [rbx + CTX_ERR], -46
.done:
    add rsp, 168
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cfg_parse_for

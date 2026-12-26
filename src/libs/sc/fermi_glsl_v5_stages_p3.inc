; =============================================================================
; fermi_glsl_v5_stages_p3.inc - st5_comp_parse_ssbo_write & fsc_v5_compile_compute
; =============================================================================

; void st5_comp_parse_ssbo_write(c=rdi, v=rsi)
plfunc st5_comp_parse_ssbo_write
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 88B (odd 5 pushes -> 88%16==8):
    ; [rsp+0..27]=idx(28B), [rsp+32..59]=rhs(28B), [rsp+64]=sr, [rsp+68]=comp
    sub rsp, 88
    mov rbx, rdi                ; c
    mov r12, rsi                ; v
    call PLT.fsc_lex_next       ; consume '['
    mov eax, [rbx + CTX_NEXTR]
    mov [rsp + 64], eax         ; sr
    mov rdi, rsp
    mov rsi, rbx
    call PLT.fsc_parse_expr
    cmp dword [rbx + CTX_TOK], FT_RBRK
    jne .c_dot
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_dot:
    mov dword [rsp + 68], -1    ; comp = -1
    cmp dword [rbx + CTX_TOK], FT_DOT
    jne .c_eq
    mov rdi, rbx
    call PLT.fsc_lex_next
    movzx eax, byte [rbx + CTX_ID]
    cmp al, 'x'
    je .cp0
    cmp al, 'r'
    je .cp0
    cmp al, 'y'
    je .cp1
    cmp al, 'g'
    je .cp1
    cmp al, 'z'
    je .cp2
    cmp al, 'b'
    je .cp2
    cmp al, 'w'
    je .cp3
    cmp al, 'a'
    jne .cp_nx
.cp3:
    mov dword [rsp + 68], 3
    jmp .cp_nx
.cp2:
    mov dword [rsp + 68], 2
    jmp .cp_nx
.cp1:
    mov dword [rsp + 68], 1
    jmp .cp_nx
.cp0:
    mov dword [rsp + 68], 0
.cp_nx:
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_eq:
    cmp dword [rbx + CTX_TOK], FT_EQ
    jne .p_rhs
    mov rdi, rbx
    call PLT.fsc_lex_next
.p_rhs:
    lea rdi, [rsp + 32]
    mov rsi, rbx
    call PLT.fsc_parse_expr
    movzx eax, byte [r12 + VAR_TYPE]
    mov ecx, 4
    cmp eax, 4
    je .sh_ok
    mov ecx, 3
    cmp eax, 2
    je .sh_ok
    mov ecx, 2
.sh_ok:
    mov rdi, rbx
    movzx esi, word [r12 + VAR_SLOT]
    movzx edx, byte [rsp + VAL_R]
    call st5_emit_ssbo_addr
    mov r13d, [rsp + 68]        ; comp
    test r13d, r13d
    js .st_vec
    jz .st_c0
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r14d, eax               ; bo
    mov rdi, rbx
    mov esi, r14d
    lea edx, [r13 * 4]
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_IADD_CC
    mov edx, 4
    mov ecx, 4
    mov r8d, r14d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_IADD_X
    mov edx, 5
    mov ecx, 5
    mov r8d, FSC_RZ
    call se_dab
.st_c0:
    mov rdi, rbx
    mov rsi, OP_ST32
    movzx edx, byte [rsp + 32 + VAL_R]
    mov ecx, 4
    xor r8d, r8d
    call se_dab
    jmp .fin
.st_vec:
    xor r15d, r15d              ; k = 0
.sv_lp:
    movzx eax, byte [r12 + VAR_TYPE]
    cmp r15d, eax
    jge .fin
    test r15d, r15d
    jz .sv_st
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r14d, eax               ; four
    mov rdi, rbx
    mov esi, r14d
    mov edx, 4
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_IADD_CC
    mov edx, 4
    mov ecx, 4
    mov r8d, r14d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_IADD_X
    mov edx, 5
    mov ecx, 5
    mov r8d, FSC_RZ
    call se_dab
.sv_st:
    xor eax, eax
    cmp byte [rsp + 32 + VAL_TYPE], 1
    cmovne eax, r15d
    mov rdi, rbx
    mov rsi, OP_ST32
    movzx edx, byte [rsp + 32 + VAL_R + rax]
    mov ecx, 4
    xor r8d, r8d
    call se_dab
    inc r15d
    jmp .sv_lp
.fin:
    mov eax, [rsp + 64]
    mov [rbx + CTX_NEXTR], eax
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
.done:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc st5_comp_parse_ssbo_write


include 'fermi_glsl_v5_stages_p3_s2.inc'

; =============================================================================
; fermi_glsl_lex_p2b.inc - fsc_lex_next tokenizer
; =============================================================================

; void fsc_lex_next(fsc_glsl_ctx_t *c)
pfunc fsc_lex_next
    push rbx
    push r12
    sub rsp, 16                 ; [rsp] = char *end
    mov rbx, rdi
    mov r12, [rbx + CTX_P]
.skip:
    movzx eax, byte [r12]
    test al, al
    jz .eof
    cmp al, ' '
    je .ws
    cmp al, 9
    jb .chk_c
    cmp al, 13
    ja .chk_c
.ws:
    inc r12
    jmp .skip
.chk_c:
    cmp al, '/'
    jne .chk_h
    cmp byte [r12 + 1], '/'
    jne .chk_blk
.sl:
    inc r12
    movzx eax, byte [r12]
    test al, al
    jz .skip
    cmp al, 10
    jne .sl
    jmp .skip
.chk_blk:
    cmp byte [r12 + 1], '*'
    jne .tok
    add r12, 2
.bl:
    movzx eax, byte [r12]
    test al, al
    jz .skip
    cmp al, '*'
    jne .bln
    cmp byte [r12 + 1], '/'
    jne .bln
    add r12, 2
    jmp .skip
.bln:
    inc r12
    jmp .bl
.chk_h:
    cmp al, '#'
    jne .tok
.hl:
    inc r12
    movzx eax, byte [r12]
    test al, al
    jz .skip
    cmp al, 10
    jne .hl
    jmp .skip
.eof:
    mov [rbx + CTX_P], r12
    mov dword [rbx + CTX_TOK], FT_EOF
    mov byte [rbx + CTX_ID], 0
    jmp .done
.tok:
    cmp al, '_'
    je .id
    mov ecx, eax
    or ecx, 32
    sub ecx, 'a'
    cmp ecx, 25
    jbe .id
    lea ecx, [rax - '0']
    cmp ecx, 9
    jbe .num
    cmp al, '.'
    jne .op
    movzx ecx, byte [r12 + 1]
    sub ecx, '0'
    cmp ecx, 9
    ja .op
.num:
    mov qword [rsp], 0
    mov rdi, r12
    mov rsi, rsp
    call PLT.strtof
    movss [rbx + CTX_NUM], xmm0
    mov rax, [rsp]
    movzx edx, byte [rax]
    or edx, 32
    cmp edx, 'f'
    je .nsuf
    cmp edx, 'u'
    jne .nfin
.nsuf:
    inc rax
.nfin:
    mov [rbx + CTX_P], rax
    mov dword [rbx + CTX_TOK], FT_NUM
    jmp .done
.id:
    xor ecx, ecx
.idlp:
    cmp ecx, 63
    jae .idend
    movzx eax, byte [r12]
    cmp al, '_'
    je .idok
    lea edx, [rax - '0']
    cmp edx, 9
    jbe .idok
    mov edx, eax
    or edx, 32
    sub edx, 'a'
    cmp edx, 25
    ja .idend
.idok:
    mov [rbx + CTX_ID + rcx], al
    inc rcx
    inc r12
    jmp .idlp
.idend:
    mov byte [rbx + CTX_ID + rcx], 0
    mov [rbx + CTX_P], r12
    mov dword [rbx + CTX_TOK], FT_ID
    jmp .done
.op:
    lea rcx, [r12 + 1]
    mov [rbx + CTX_P], rcx
    movzx edx, byte [r12 + 1]
    lea rcx, [k_single_toks]
.slp:
    movzx r8d, byte [rcx]
    test r8b, r8b
    jz .op2
    cmp al, r8b
    je .s_hit
    add rcx, 2
    jmp .slp
.s_hit:
    movzx eax, byte [rcx + 1]
    mov [rbx + CTX_TOK], eax
    jmp .done
.op2:
    mov rdi, rbx
    mov esi, eax
    call lex_op2_dispatch
.done:
    add rsp, 16
    pop r12
    pop rbx
    pret
pendfunc fsc_lex_next

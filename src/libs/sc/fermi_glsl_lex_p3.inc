; =============================================================================
; fermi_glsl_lex_p3.inc - 2-char operators & qualifier helpers
; =============================================================================

; void lex_op2_dispatch(fsc_glsl_ctx_t *c=rdi, int p0=esi, int p1=edx)
plfunc lex_op2_dispatch
    cmp sil, '&'
    je .amp
    cmp sil, '|'
    je .bar
    cmp sil, '+'
    je .pls
    cmp sil, '-'
    je .mns
    cmp sil, '*'
    je .mul
    cmp sil, '/'
    je .div
    cmp sil, '='
    je .eq
    cmp sil, '!'
    je .bng
    cmp sil, '<'
    je .lt
    cmp sil, '>'
    je .gt
    mov dword [rdi + CTX_ERR], -1
    mov dword [rdi + CTX_TOK], FT_EOF
    pret
.amp:
    mov eax, FT_BAND
    cmp dl, '&'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_ANDAND
    jmp .st
.bar:
    mov eax, FT_BOR
    cmp dl, '|'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_OROR
    jmp .st
.pls:
    mov eax, FT_ADD
    cmp dl, '='
    je .pl_e
    cmp dl, '+'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_INC
    jmp .st
.pl_e:
    inc qword [rdi + CTX_P]
    mov eax, FT_ADDEQ
    jmp .st
.mns:
    mov eax, FT_SUB
    cmp dl, '='
    je .mn_e
    cmp dl, '-'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_DEC
    jmp .st
.mn_e:
    inc qword [rdi + CTX_P]
    mov eax, FT_SUBEQ
    jmp .st
.mul:
    mov eax, FT_MUL
    cmp dl, '='
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_MULEQ
    jmp .st
.div:
    mov eax, FT_DIV
    cmp dl, '='
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_DIVEQ
    jmp .st
.eq:
    mov eax, FT_EQ
    cmp dl, '='
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_EQEQ
    jmp .st
.bng:
    mov eax, FT_BANG
    cmp dl, '='
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_NEQ
    jmp .st
.lt:
    mov eax, FT_LT
    cmp dl, '='
    je .le
    cmp dl, '<'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_SHL
    jmp .st
.le:
    inc qword [rdi + CTX_P]
    mov eax, FT_LE
    jmp .st
.gt:
    mov eax, FT_GT
    cmp dl, '='
    je .ge
    cmp dl, '>'
    jne .st
    inc qword [rdi + CTX_P]
    mov eax, FT_SHR
    jmp .st
.ge:
    inc qword [rdi + CTX_P]
    mov eax, FT_GE
.st:
    mov [rdi + CTX_TOK], eax
    pret
pendfunc lex_op2_dispatch

; void lex_cpy31(char *dst=rdi, const char *src=rsi)
plfunc lex_cpy31
    xor ecx, ecx
.lp:
    cmp ecx, 31
    jae .z
    mov al, [rsi + rcx]
    mov [rdi + rcx], al
    test al, al
    jz .r
    inc ecx
    jmp .lp
.z:
    mov byte [rdi + 31], 0
.r:
    pret
pendfunc lex_cpy31

; uint32_t lex_ty_nfl(int ty=edi)
plfunc lex_ty_nfl
    mov eax, 16
    cmp edi, FSC_TY_MAT4
    je .r
    mov eax, 12
    cmp edi, FSC_TY_MAT3
    je .r
    mov eax, 8
    cmp edi, FSC_TY_MAT2
    je .r
    mov eax, edi
.r:
    pret
pendfunc lex_ty_nfl

; void lex_skip_qual(fsc_glsl_ctx_t *c=rdi)
plfunc lex_skip_qual
    push rbx
    sub rsp, 8
    mov rbx, rdi
.lp:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .r
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_qual_tbl]
    call lex_lookup_tbl
    test eax, eax
    jz .r
    mov rdi, rbx
    call fsc_lex_next
    jmp .lp
.r:
    add rsp, 8
    pop rbx
    pret
pendfunc lex_skip_qual

include 'fermi_glsl_lex_p4.inc'

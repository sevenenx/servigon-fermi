; =============================================================================
; fermi_glsl_lex_p2.inc - fsc_alloc_r, fsc_alloc_r_aligned, fsc_find_var, fsc_parse_type
; =============================================================================

; uint32_t fsc_alloc_r(fsc_glsl_ctx_t *c)
pfunc fsc_alloc_r
    mov eax, [rdi + CTX_NEXTR]
    cmp eax, 62
    jae .ovf
    lea edx, [rax + 1]
    mov [rdi + CTX_NEXTR], edx
    cmp edx, [rdi + CTX_MAXR]
    jbe .ok
    mov [rdi + CTX_MAXR], edx
.ok:
    pret
.ovf:
    mov dword [rdi + CTX_ERR], -2
    mov eax, 61
    pret
pendfunc fsc_alloc_r

; uint32_t fsc_alloc_r_aligned(fsc_glsl_ctx_t *c, uint32_t align)
pfunc fsc_alloc_r_aligned
    mov eax, [rdi + CTX_NEXTR]
    lea ecx, [rsi - 1]
    add eax, ecx
    not ecx
    and eax, ecx                ; r = (next_r + align - 1) & ~(align - 1)
    lea edx, [rax + rsi]
    cmp edx, 62
    ja .ovf
    mov [rdi + CTX_NEXTR], edx
    cmp edx, [rdi + CTX_MAXR]
    jbe .ok
    mov [rdi + CTX_MAXR], edx
.ok:
    pret
.ovf:
    mov dword [rdi + CTX_ERR], -2
    xor eax, eax
    pret
pendfunc fsc_alloc_r_aligned

; fsc_var_t *fsc_find_var(fsc_glsl_ctx_t *c, const char *name)
pfunc fsc_find_var
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    mov r13d, [rbx + CTX_NVARS]
    dec r13d
.lp:
    test r13d, r13d
    js .nf
    movsxd rax, r13d
    imul rax, rax, SZ_VAR
    lea rdi, [rbx + CTX_VARS + rax]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jnz .nx
    movsxd rax, r13d
    imul rax, rax, SZ_VAR
    lea rax, [rbx + CTX_VARS + rax]
    jmp .ret
.nx:
    dec r13d
    jmp .lp
.nf:
    xor eax, eax
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_find_var

; Local helper: int lex_lookup_tbl(const char *id=rdi, const uint8_t *tbl=rsi)
plfunc lex_lookup_tbl
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
.lp:
    cmp byte [r12], 0
    je .nf
    mov rdi, rbx
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jz .hit
.sk:
    inc r12
    cmp byte [r12 - 1], 0
    jne .sk
    inc r12
    jmp .lp
.hit:
    inc r12
    cmp byte [r12 - 1], 0
    jne .hit
    movzx eax, byte [r12]
    jmp .ret
.nf:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc lex_lookup_tbl

; int fsc_parse_type(const char *id)
pfunc fsc_parse_type
    lea rsi, [k_type_tbl]
    call lex_lookup_tbl
    pret
pendfunc fsc_parse_type

include 'fermi_glsl_lex_p2b.inc'

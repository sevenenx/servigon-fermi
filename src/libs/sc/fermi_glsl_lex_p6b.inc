; =============================================================================
; fermi_glsl_lex_p6b.inc - fsc_parse_globals (part 2b: unif, vary, out, ret)
; =============================================================================

.do_unif:
    cmp dword [r12 + PR_NUNIFS], 32
    jae .push_v
    mov edi, [rsp + 124]
    call lex_ty_nfl
    mov r14d, [rsp + 128]
    mov ecx, 16
    cmp eax, 4
    jae .u_al
    cmp r14d, 1
    ja .u_al
    mov ecx, 8
    cmp eax, 2
    je .u_al
    mov ecx, 4
.u_al:
    mov r15d, [r12 + PR_CB0]
    lea edx, [rcx - 1]
    add r15d, edx
    not edx
    and r15d, edx
    lea edx, [rax * 4]
    cmp r14d, 1
    jbe .u_es
    cmp eax, 4
    jae .u_es
    mov edx, 16
.u_es:
    imul edx, r14d
    add edx, r15d
    cmp edx, 1024
    ja .err4
    mov [rsp + 64 + VAR_SLOT], r15w
    mov [r12 + PR_CB0], edx
    mov eax, [r12 + PR_NUNIFS]
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NUNIFS], eax
    lea rdi, [r12 + PR_UNIFS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    jmp .push_v
.do_vary:
    mov eax, [r12 + PR_NVARYS]
    cmp eax, 8
    jae .push_v
    mov r14d, [rsp + 108]
    test r14d, r14d
    jns .va_vp
    mov r14d, eax
.va_vp:
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_FP
    jne .va_st
    mov r13, [rbx + CTX_VPREF]
    test r13, r13
    jz .va_st
    xor r15d, r15d
.va_lp:
    cmp r15d, [r13 + PR_NVARYS]
    jae .va_st
    imul rax, r15, SZ_VAR
    lea rdi, [r13 + PR_VARYS + rax]
    lea rsi, [rsp + 64]
    call PLT.strcmp
    test eax, eax
    jnz .va_nx
    imul rax, r15, SZ_VAR
    movzx r14d, word [r13 + PR_VARYS + rax + VAR_SLOT]
    jmp .va_st
.va_nx:
    inc r15d
    jmp .va_lp
.va_st:
    mov [rsp + 64 + VAR_SLOT], r14w
    mov eax, [r12 + PR_NVARYS]
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NVARYS], eax
    lea rdi, [r12 + PR_VARYS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    jmp .push_v
.do_out:
    mov ecx, [rsp + 108]
    cmp ecx, 4
    jb .out_ok
    xor ecx, ecx
.out_ok:
    mov [rsp + 64 + VAR_SLOT], cx
    mov eax, 1
    shl eax, cl
    or [r12 + PR_MRT], eax
.push_v:
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .lp
    imul rdx, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea rdi, [rbx + CTX_VARS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    jmp .lp
.err3:
    mov dword [rbx + CTX_ERR], -3
    jmp .err
.err4:
    mov dword [rbx + CTX_ERR], -4
.err:
    mov eax, -1
    jmp .ret
.ok:
    xor eax, eax
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_parse_globals

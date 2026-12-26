; =============================================================================
; fermi_glsl_builtin_p3.inc - fsc_emit_builtin (dot, length, normalize)
; =============================================================================

; void fsc_emit_builtin(c=rdi, fn=rsi, a=rdx, n=ecx, res=r8)
pfunc fsc_emit_builtin
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov [rsp], ecx
    mov r14, r8
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    cmp dword [rsp], 2
    jne .c_len
    mov rdi, r12
    lea rsi, [k_b_dot]
    call PLT.strcmp
    test eax, eax
    jnz .c_len
    mov rdi, rbx
    mov rsi, r13
    lea rdx, [r13 + SZ_VAL]
    call bi_dot
    mov byte [r14 + VAL_TYPE], 1
    mov [r14 + VAL_R], al
    jmp .done
.c_len:
    cmp dword [rsp], 1
    jne .c_cross
    mov rdi, r12
    lea rsi, [k_b_length]
    call PLT.strcmp
    test eax, eax
    jnz .c_norm
    mov rdi, rbx
    mov rsi, r13
    mov rdx, r13
    call bi_dot
    mov [rsp + 8], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    mov esi, eax
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, r15d
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r15d
    mov ecx, r15d
    mov r8d, 5
    call se_dab
    mov byte [r14 + VAL_TYPE], 1
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R], al
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, eax
    mov ecx, r15d
    mov r8d, 4
    call se_dab
    jmp .done
.c_norm:
    mov rdi, r12
    lea rsi, [k_b_norm]
    call PLT.strcmp
    test eax, eax
    jnz .c_cross
    mov rdi, rbx
    mov rsi, r13
    mov rdx, r13
    call bi_dot
    mov [rsp + 8], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FADD
    mov edx, [rsp + 16]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 16]
    mov ecx, [rsp + 16]
    mov r8d, 5
    call se_dab
    movzx eax, byte [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.n_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, eax
    movzx ecx, byte [r13 + VAL_R + r15]
    mov r8d, [rsp + 16]
    call se_dab
    inc r15d
    jmp .n_lp

include 'fermi_glsl_builtin_p3b.inc'

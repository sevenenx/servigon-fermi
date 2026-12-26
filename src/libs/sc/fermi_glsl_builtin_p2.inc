; =============================================================================
; fermi_glsl_builtin_p2.inc - bi_scalar_sfu (part 1: abs, sqrt, sin, cos)
; =============================================================================

; uint32_t bi_scalar_sfu(c=rdi, fn=rsi, ra=edx)
plfunc bi_scalar_sfu
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    mov r13d, edx
    call PLT.fsc_alloc_r
    mov r14d, eax
    mov rdi, r12
    lea rsi, [k_b_abs]
    call PLT.strcmp
    test eax, eax
    jnz .c_sqrt
    mov rdi, rbx
    mov rsi, OP_FABS
    mov edx, r14d
    mov ecx, r13d
    xor r8d, r8d
    call se_dab
    jmp .ret
.c_sqrt:
    mov rdi, r12
    lea rsi, [k_b_sqrt]
    call PLT.strcmp
    test eax, eax
    jnz .c_sin
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax
    mov rdi, rbx
    mov esi, eax
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, r15d
    mov ecx, r13d
    mov r8d, [rsp]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r15d
    mov ecx, r15d
    mov r8d, 5
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 4
    call se_dab
    jmp .ret
.c_sin:
    mov rdi, r12
    lea rsi, [k_b_sin]
    call PLT.strcmp
    test eax, eax
    jnz .c_cos
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    mov rsi, OP_PRESIN
    mov edx, r15d
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 1
    call se_dab
    jmp .ret
.c_cos:
    mov rdi, r12
    lea rsi, [k_b_cos]
    call PLT.strcmp
    test eax, eax
    jnz .c_exp2
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax
    mov rdi, rbx
    mov rsi, OP_PRESIN
    mov edx, r15d
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    xor r8d, r8d
    call se_dab
    jmp .ret

include 'fermi_glsl_builtin_p2b.inc'

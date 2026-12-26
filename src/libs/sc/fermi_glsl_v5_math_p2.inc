; =============================================================================
; fermi_glsl_v5_math_p2.inc - v5m_scalar & v5m_mat_load_regs
; =============================================================================

; uint32_t v5m_scalar(c=rdi, fn=rsi, ra=edx)
plfunc v5m_scalar
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=r0, [rsp+4]=r1, [rsp+8]=r2, [rsp+12]=r3
    mov rbx, rdi
    mov r12, rsi
    mov r13d, edx
    ; MUST allocate rd FIRST (exact C behavior!)
    call PLT.fsc_alloc_r
    mov r14d, eax               ; rd
    mov rdi, r12
    lea rsi, [k_m_exp]
    call PLT.strcmp
    test eax, eax
    jnz .c_log
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; k
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; t
    mov rdi, rbx
    mov esi, [rsp]
    mov edx, F32_LOG2E
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r15d
    mov ecx, r13d
    mov r8d, [rsp]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_PREEX2
    mov edx, r15d
    mov ecx, r15d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 2
    call se_dab
    jmp .ret_rd
.c_log:
    mov rdi, r12
    lea rsi, [k_m_log]
    call PLT.strcmp
    test eax, eax
    jnz .c_tan
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; k
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; eps
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; t
    mov rdi, rbx
    mov esi, [rsp + 4]
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, r15d
    mov ecx, r13d
    mov r8d, [rsp + 4]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r15d
    mov ecx, r15d
    mov r8d, 3
    call se_dab
    mov rdi, rbx
    mov esi, [rsp]
    mov edx, F32_LN2
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r14d
    mov ecx, r15d
    mov r8d, [rsp]
    call se_dab
    jmp .ret_rd
.c_tan:
    mov rdi, r12
    lea rsi, [k_m_tan]
    call PLT.strcmp
    test eax, eax
    jnz .c_atan
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; p
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; s
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; co
    mov rdi, rbx
    mov rsi, OP_PRESIN
    mov edx, [rsp]
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 4]
    mov ecx, [rsp]
    mov r8d, 1
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r15d
    mov ecx, [rsp]
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, r15d
    mov ecx, r15d
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r14d
    mov ecx, [rsp + 4]
    mov r8d, r15d
    call se_dab
    jmp .ret_rd
.c_atan:
    mov rdi, r12
    lea rsi, [k_m_atan]
    call PLT.strcmp
    test eax, eax
    jnz .c_isqrt
    mov rdi, rbx
    mov esi, r13d
    call v5m_atan1
    jmp .ret
.c_isqrt:
    mov rdi, r12
    lea rsi, [k_m_isqrt]
    call PLT.strcmp
    test eax, eax
    jnz .c_ceil
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; eps
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; t
    mov rdi, rbx
    mov esi, [rsp]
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
    mov edx, r14d
    mov ecx, r15d
    mov r8d, 5
    call se_dab
    jmp .ret_rd

include 'fermi_glsl_v5_math_p2_s2.inc'

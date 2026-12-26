; =============================================================================
; fermi_glsl_v5_math_p4.inc - fsc_emit_v5_builtin (part 2: refract, atan2,
;                             texelFetch/Grad, transpose/inverse, scalar)
; =============================================================================

.c_refr:
    cmp dword [rsp], 3
    jne .c_tf
    mov rdi, r12
    lea rsi, [k_m_refr]
    call PLT.strcmp
    test eax, eax
    jnz .c_tf
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; ndoti
    movzx eax, byte [r13 + SZ_VAL * 2 + VAL_R]
    mov [rsp + 8], eax          ; eta
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax         ; one
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; z
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 4]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R]
    movzx r8d, byte [r13 + VAL_R]
    call se_dab
    mov r15d, 1
.rf_d:
    movzx eax, byte [r13 + VAL_TYPE]
    cmp r15d, eax
    jge .rf_k
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 4]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R + r15]
    movzx r8d, byte [r13 + VAL_R + r15]
    mov r9d, [rsp + 4]
    call se_dabc
    inc r15d
    jmp .rf_d
.rf_k:
    ; k(20), e2(24), n2(28), sqk(32), fac(36), kp(40), eps(44)
    xor r15d, r15d
.rf_al:
    cmp r15d, 7
    jge .rf_em
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20 + r15 * 4], eax
    inc r15d
    jmp .rf_al
.rf_em:
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_ONE
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 16]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 24]
    mov ecx, [rsp + 8]
    mov r8d, ecx
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 28]
    mov ecx, [rsp + 4]
    mov r8d, ecx
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 28]
    mov ecx, [rsp + 12]
    mov r8d, [rsp + 28]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    mov ecx, [rsp + 24]
    mov r8d, [rsp + 28]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 20]
    mov ecx, [rsp + 12]
    mov r8d, [rsp + 20]
    call se_dab
    mov rdi, rbx
    mov esi, [rsp + 44]
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 40]
    mov ecx, [rsp + 20]
    mov r8d, [rsp + 44]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 32]
    mov ecx, [rsp + 40]
    mov r8d, 5
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 32]
    mov ecx, [rsp + 32]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 36]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 4]
    mov r9d, [rsp + 32]
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 1
    xor ecx, ecx
    mov r8d, [rsp + 20]
    mov r9d, [rsp + 16]
    call se_setp
    movzx eax, byte [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.rf_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .ret1
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 48], eax         ; v
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 52], eax         ; nf
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 48]
    mov ecx, [rsp + 8]
    movzx r8d, byte [r13 + VAL_R + r15]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 52]
    mov ecx, [rsp + 36]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + r15]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 48]
    mov ecx, [rsp + 48]
    mov r8d, [rsp + 52]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_SELP
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 16]
    mov r8d, [rsp + 48]
    xor r9d, r9d
    call se_dabc
    inc r15d
    jmp .rf_lp
.c_atan2:
    mov rdi, r12
    lea rsi, [k_m_atan]
    call PLT.strcmp
    test eax, eax
    jnz .c_tf
    ; invx(4), q(8), eps(12), ax(16), sx(20)
    xor r15d, r15d

include 'fermi_glsl_v5_math_p4_s2.inc'

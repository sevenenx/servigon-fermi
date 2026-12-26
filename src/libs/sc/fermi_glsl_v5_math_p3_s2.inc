; fermi_glsl_v5_math_p3_s2.inc (continuation of fermi_glsl_v5_math_p3.inc)
.c_dist:
    mov rdi, r12
    lea rsi, [k_m_dist]
    call PLT.strcmp
    test eax, eax
    jnz .c_atan2
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; sq
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax          ; d0
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax         ; eps
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; t
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, [rsp + 8]
    movzx ecx, byte [r13 + VAL_R]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 4]
    mov ecx, [rsp + 8]
    mov r8d, ecx
    call se_dab
    mov r15d, 1
.ds_lp:
    movzx eax, byte [r13 + VAL_TYPE]
    cmp r15d, eax
    jge .ds_fin
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; di
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, eax
    movzx ecx, byte [r13 + VAL_R + r15]
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + r15]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 4]
    mov ecx, [rsp + 20]
    mov r8d, ecx
    mov r9d, [rsp + 4]
    call se_dabc
    inc r15d
    jmp .ds_lp
.ds_fin:
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 16]
    mov ecx, [rsp + 4]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 16]
    mov ecx, [rsp + 16]
    mov r8d, 5
    call se_dab
    mov byte [r14 + VAL_TYPE], 1
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R], al
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, eax
    mov ecx, [rsp + 16]
    mov r8d, 4
    call se_dab
    jmp .ret1

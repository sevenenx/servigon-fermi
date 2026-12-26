; fermi_glsl_v5_math_p4_s2.inc (continuation of fermi_glsl_v5_math_p4.inc)
.at_al:
    cmp r15d, 5
    jge .at_em
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4 + r15 * 4], eax
    inc r15d
    jmp .at_al
.at_em:
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_EPS
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FABS
    mov edx, [rsp + 16]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R]
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 20]
    mov ecx, [rsp + 16]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 4]
    mov ecx, [rsp + 20]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 8]
    movzx ecx, byte [r13 + VAL_R]
    mov r8d, [rsp + 4]
    call se_dab
    mov byte [r14 + VAL_TYPE], 1
    mov rdi, rbx
    mov esi, [rsp + 8]
    call v5m_atan1
    mov [r14 + VAL_R], al
    jmp .ret1

include 'fermi_glsl_v5_math_p5.inc'

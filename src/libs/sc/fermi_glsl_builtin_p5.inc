; =============================================================================
; fermi_glsl_builtin_p5.inc - fsc_emit_builtin (pow, min/max)
; =============================================================================

.c_pow:
    cmp dword [rsp], 2
    jne .c_clamp
    mov rdi, r12
    lea rsi, [k_b_pow]
    call PLT.strcmp
    test eax, eax
    jnz .c_minmax
    movzx eax, byte [r13 + VAL_TYPE]
    movzx ecx, byte [r13 + SZ_VAL + VAL_TYPE]
    cmp eax, ecx
    cmovb eax, ecx
    mov [rsp + 8], eax
    mov [r14 + VAL_TYPE], al
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    mov esi, eax
    mov edx, F32_EPS
    call se_mov32i
    xor r15d, r15d
.pw_lp:
    cmp r15d, [rsp + 8]
    jae .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, r13
    mov esi, r15d
    call bi_comp
    mov ecx, eax
    mov rdi, rbx
    mov rsi, OP_FMAX
    mov edx, [rsp + 16]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 16]
    mov ecx, [rsp + 16]
    mov r8d, 3
    call se_dab
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call bi_comp
    mov r8d, eax
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 16]
    mov ecx, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_PREEX2
    mov edx, [rsp + 20]
    mov ecx, [rsp + 16]
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MUFU
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 20]
    mov r8d, 2
    call se_dab
    inc r15d
    jmp .pw_lp
.c_minmax:
    mov rdi, r12
    lea rsi, [k_b_min]
    call PLT.strcmp
    test eax, eax
    jz .do_mm
    mov rdi, r12
    lea rsi, [k_b_max]
    call PLT.strcmp
    test eax, eax
    jnz .c_step
.do_mm:
    movzx eax, byte [r13 + VAL_TYPE]
    movzx ecx, byte [r13 + SZ_VAL + VAL_TYPE]
    cmp eax, ecx
    cmovb eax, ecx
    mov [rsp + 8], eax
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.mm_lp:
    cmp r15d, [rsp + 8]
    jae .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, r13
    mov esi, r15d
    call bi_comp
    mov [rsp + 12], eax
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call bi_comp
    mov r8d, eax
    mov rsi, OP_FMIN
    mov rdx, OP_FMAX
    cmp byte [r12 + 1], 'a'
    cmove rsi, rdx
    mov rdi, rbx
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 12]
    call se_dab
    inc r15d
    jmp .mm_lp

include 'fermi_glsl_builtin_p5b.inc'
include 'fermi_glsl_builtin_p6.inc'

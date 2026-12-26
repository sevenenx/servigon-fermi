; =============================================================================
; fermi_glsl_builtin_p6.inc - fsc_emit_builtin (step, v5 fallback, scalar SFU)
; =============================================================================

.c_step:
    mov rdi, r12
    lea rsi, [k_b_step]
    call PLT.strcmp
    test eax, eax
    jnz .c_v5
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 12], eax
    mov rdi, rbx
    mov esi, [rsp + 8]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 12]
    mov edx, F32_ONE
    call se_mov32i
    movzx eax, byte [r13 + SZ_VAL + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.st_lp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, r13
    mov esi, r15d
    call bi_comp
    mov r9d, eax
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 1
    xor ecx, ecx
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + r15]
    call se_setp
    mov rdi, rbx
    mov rsi, OP_SELP
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 12]
    xor r9d, r9d
    call se_dabc
    inc r15d
    jmp .st_lp

include 'fermi_glsl_builtin_p6b.inc'

; fermi_glsl_expr_p3_s2.inc (continuation of fermi_glsl_expr_p3.inc)
.m_ctor:
    mov edx, 4
    cmp r14d, FSC_TY_MAT4
    je .md_ok
    mov edx, 3
    cmp r14d, FSC_TY_MAT3
    je .md_ok
    mov edx, 2
.md_ok:
    imul edx, edx               ; dim*dim
    mov [rbx + VAL_TYPE], r14b
    mov byte [rbx + VAL_ISMAT], 2
    xor ecx, ecx                ; k = 0
    xor r15d, r15d              ; a = 0
.mp_a:
    cmp r15d, r13d
    jge .done
    cmp ecx, edx
    jge .done
    imul rax, r15, SZ_VAL
    lea r11, [rsp + 64 + rax]
    movzx r9d, byte [r11 + VAL_TYPE]
    xor r8d, r8d
.mp_j:
    cmp r8d, r9d
    jge .mp_anx
    cmp ecx, edx
    jge .done
    mov r10b, [r11 + VAL_R + r8]
    mov [rbx + VAL_MATR + rcx], r10b
    inc ecx
    inc r8d
    jmp .mp_j
.mp_anx:
    inc r15d
    jmp .mp_a
.do_fn:
    mov rdi, r12
    mov rsi, rsp
    lea rdx, [rsp + 64]
    lea rcx, [rsp + 232]
    mov r8d, r13d
    mov r9, rbx
    call PLT.fsc_v5_call_fn
    test eax, eax
    jnz .done
    mov rdi, r12
    mov rsi, rsp
    lea rdx, [rsp + 64]
    mov ecx, r13d
    mov r8, rbx
    call PLT.fsc_emit_builtin
    jmp .done

; fermi_glsl_expr_p2_s2.inc (continuation of fermi_glsl_expr_p2.inc)
.va_lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .vk_init
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r15], al
    inc r15d
    jmp .va_lp
.vk_init:
    mov dword [rsp + 28], 0
.vk_lp:
    mov eax, [rsp + 28]
    cmp eax, [rsp + 12]
    jge .done
    imul eax, [rsp + 8]
    movzx edx, word [r13 + VAR_SLOT]
    add eax, edx
    and eax, 0xFFFF
    mov [rsp + 32], eax
    mov eax, [rsp + 28]
    test eax, eax
    jz .vi_init
    cvtsi2ss xmm0, eax
    movd edx, xmm0
    mov rdi, r12
    mov esi, [rsp + 16]
    call se_mov32i
    mov rdi, r12
    mov rsi, OP_FSETP
    mov edx, 2
    xor ecx, ecx
    mov rax, [rsp]
    movzx r8d, byte [rax + VAL_R]
    mov r9d, [rsp + 16]
    call se_setp
.vi_init:
    xor r15d, r15d
.vi_lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .vk_nx
    movzx r14d, byte [rbx + VAL_R + r15]
    mov edx, r14d
    cmp dword [rsp + 28], 0
    cmovne edx, [rsp + 20]
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    movzx ecx, byte [r13 + VAR_BANK]
    mov r8d, [rsp + 32]
    lea r8d, [r8 + r15 * 4]
    call se_ldc
    cmp dword [rsp + 28], 0
    je .vi_nx
    mov rdi, r12
    mov rsi, OP_SELP
    mov edx, r14d
    mov ecx, [rsp + 20]
    mov r8d, r14d
    xor r9d, r9d
    call se_dabc
.vi_nx:
    inc r15d
    jmp .vi_lp
.vk_nx:
    inc dword [rsp + 28]
    jmp .vk_lp
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_load_unif_arr

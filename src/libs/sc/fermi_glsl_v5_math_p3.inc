; =============================================================================
; fermi_glsl_v5_math_p3.inc - v5m_mat_load_regs & fsc_emit_v5_builtin (part 1)
; =============================================================================

; int v5m_mat_load_regs(c=rdi, m=rsi, dim=edx, out=rcx)
plfunc v5m_mat_load_regs
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; c
    mov r12, rsi                ; m
    mov r13d, edx               ; dim
    mov r14, rcx                ; out
    cmp byte [r12 + VAL_ISMAT], 2
    jne .c1
    mov rdi, r14
    lea rsi, [r12 + VAL_MATR]
    mov edx, 16
    call PLT.memcpy
    xor eax, eax
    jmp .ret
.c1:
    cmp byte [r12 + VAL_ISMAT], 1
    jne .err
    xor r15d, r15d              ; r = 0
.rlp:
    cmp r15d, r13d
    jge .ok
    xor ecx, ecx
    mov [rsp], ecx              ; k = 0
.klp:
    mov ecx, [rsp]
    cmp ecx, r13d
    jge .rnx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov ecx, [rsp]
    mov edx, r15d
    imul edx, r13d
    add edx, ecx
    mov [r14 + rdx], al
    mov r8d, r15d
    shl r8d, 4
    lea r8d, [r8 + rcx * 4]
    movzx edx, word [r12 + VAL_CBOFF]
    add r8d, edx
    mov rdi, rbx
    mov rsi, OP_LDC32_BANK
    mov edx, eax
    movzx ecx, byte [r12 + VAL_BANK]
    call se_ldc
    inc dword [rsp]
    jmp .klp
.rnx:
    inc r15d
    jmp .rlp
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc v5m_mat_load_regs

; int fsc_emit_v5_builtin(c=rdi, fn=rsi, a=rdx, n=ecx, res=r8)
pfunc fsc_emit_v5_builtin
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88                 ; [rsp]=n, [rsp+4..67]=temps, [rsp+68..83]=mr[16]
    mov rbx, rdi                ; c
    mov r12, rsi                ; fn
    mov r13, rdx                ; a
    mov [rsp], ecx              ; n
    mov r14, r8                 ; res
    ; mod(x, y)
    cmp ecx, 2
    jne .c_refr
    mov rdi, r12
    lea rsi, [k_m_mod]
    call PLT.strcmp
    test eax, eax
    jnz .c_dist
    movzx eax, byte [r13 + VAL_TYPE]
    movzx ecx, byte [r13 + SZ_VAL + VAL_TYPE]
    cmp eax, ecx
    cmovb eax, ecx
    mov [rsp + 4], eax          ; cnt
    mov [r14 + VAL_TYPE], al
    xor r15d, r15d
.md_lp:
    cmp r15d, [rsp + 4]
    jge .ret1
    mov rdi, r13
    mov esi, r15d
    call v5m_c
    mov [rsp + 8], eax          ; x
    lea rdi, [r13 + SZ_VAL]
    mov esi, r15d
    call v5m_c
    mov [rsp + 12], eax         ; y
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; inv
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; q
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAL_R + r15], al
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 16]
    mov ecx, [rsp + 12]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FLOOR
    mov edx, [rsp + 20]
    mov ecx, [rsp + 20]
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    mov ecx, [rsp + 20]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSUB
    movzx edx, byte [r14 + VAL_R + r15]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 20]
    call se_dab
    inc r15d
    jmp .md_lp

include 'fermi_glsl_v5_math_p3_s2.inc'

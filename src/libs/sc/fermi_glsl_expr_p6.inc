; =============================================================================
; fermi_glsl_expr_p6.inc - ex_binop, mul/add/bit, fsc_parse_cond_expr, fsc_parse_expr
; =============================================================================

; void ex_binop(out=rdi, c=rsi, op=edx, a=rcx, b=r8)
plfunc ex_binop
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [rsp]=op, [rsp+4]=cnt, [rsp+8]=ra, [rsp+12]=rb, [rsp+16]=rd, [rsp+20..28]=tmp
    mov rbx, rdi
    mov r12, rsi
    mov [rsp], edx
    mov r13, rcx
    mov r14, r8
    cmp edx, FT_MUL
    jne .not_mm
    cmp byte [r13 + VAL_ISMAT], 0
    je .not_mm
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, r14
    call ex_mat_mul_vec
    jmp .done
.not_mm:
    mov rdi, rbx
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    movzx eax, byte [r13 + VAL_TYPE]
    movzx ecx, byte [r14 + VAL_TYPE]
    cmp eax, ecx
    cmovb eax, ecx
    mov [rsp + 4], eax
    mov [rbx + VAL_TYPE], al
    xor r15d, r15d
.lp:
    cmp r15d, [rsp + 4]
    jge .done
    xor eax, eax
    cmp byte [r13 + VAL_TYPE], 1
    cmovne eax, r15d
    movzx eax, byte [r13 + VAL_R + rax]
    mov [rsp + 8], eax          ; ra
    xor eax, eax
    cmp byte [r14 + VAL_TYPE], 1
    cmovne eax, r15d
    movzx eax, byte [r14 + VAL_R + rax]
    mov [rsp + 12], eax         ; rb
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; rd
    mov [rbx + VAL_R + r15], al
    mov eax, [rsp]
    cmp eax, FT_ADD
    je .o_add
    cmp eax, FT_SUB
    je .o_sub
    cmp eax, FT_MUL
    je .o_mul
    cmp eax, FT_DIV
    je .o_div
    cmp eax, FT_MOD
    je .o_mod
    ; Bitwise (&, |, ^)
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; ia
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 24], eax         ; ib
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 28], eax         ; ir
    mov rdi, r12
    mov rsi, OP_F2I_S32
    mov edx, [rsp + 20]
    mov ecx, [rsp + 8]
    call se_ds26
    mov rdi, r12
    mov rsi, OP_F2I_S32
    mov edx, [rsp + 24]
    mov ecx, [rsp + 12]
    call se_ds26
    mov r8d, 2
    cmp dword [rsp], FT_BAND
    jne .bw1
    xor r8d, r8d
    jmp .bw_go
.bw1:
    cmp dword [rsp], FT_BOR
    jne .bw_go
    mov r8d, 1
.bw_go:
    mov rdi, r12
    mov esi, [rsp + 28]
    mov edx, [rsp + 20]
    mov ecx, [rsp + 24]
    call se_lop
    mov rdi, r12
    mov rsi, OP_I2F_S32
    mov edx, [rsp + 16]
    mov ecx, [rsp + 28]
    call se_ds26
    jmp .nx
.o_add:
    mov rsi, OP_FADD
    jmp .o_3
.o_sub:
    mov rsi, OP_FSUB
    jmp .o_3
.o_mul:
    mov rsi, OP_FMUL
.o_3:
    mov rdi, r12
    mov edx, [rsp + 16]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 12]
    call se_dab
    jmp .nx
.o_div:
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; inv
    mov rdi, r12
    mov rsi, OP_MUFU
    mov edx, eax
    mov ecx, [rsp + 12]
    mov r8d, 4
    call se_dab
    mov rdi, r12
    mov rsi, OP_FMUL
    mov edx, [rsp + 16]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 20]
    call se_dab
    jmp .nx
.o_mod:
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; inv
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 24], eax         ; q
    mov rdi, r12
    mov rsi, OP_MUFU
    mov edx, [rsp + 20]
    mov ecx, [rsp + 12]
    mov r8d, 4
    call se_dab
    mov rdi, r12
    mov rsi, OP_FMUL
    mov edx, [rsp + 24]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 20]
    call se_dab
    mov rdi, r12
    mov rsi, OP_FLOOR
    mov edx, [rsp + 24]
    mov ecx, [rsp + 24]
    call se_ds26
    mov rdi, r12
    mov rsi, OP_FMUL
    mov edx, [rsp + 24]
    mov ecx, [rsp + 24]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, r12
    mov rsi, OP_FSUB
    mov edx, [rsp + 16]
    mov ecx, [rsp + 8]
    mov r8d, [rsp + 24]
    call se_dab
.nx:
    inc r15d
    jmp .lp
.done:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_binop

include 'fermi_glsl_expr_p7.inc'

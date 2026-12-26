; =============================================================================
; fermi_glsl_v5_math_p5.inc - texelFetch/Grad, transpose/inverse, scalar v5
; =============================================================================

.c_tf:
    cmp dword [rsp], 2
    jl .c_mat
    mov rdi, r12
    lea rsi, [k_m_tfetch]
    call PLT.strcmp
    mov [rsp + 4], eax          ; 0 if texelFetch
    test eax, eax
    jz .do_tf
    mov rdi, r12
    lea rsi, [k_m_tgrad]
    call PLT.strcmp
    test eax, eax
    jnz .c_mat
.do_tf:
    movzx eax, word [r13 + VAL_CBOFF]
    and eax, 7
    mov [rsp + 8], eax          ; unit
    mov rdi, rbx
    mov esi, 4
    call PLT.fsc_alloc_r_aligned
    mov [rsp + 12], eax         ; d4
    mov rdi, rbx
    mov esi, 2
    call PLT.fsc_alloc_r_aligned
    mov r15d, eax               ; uv
    cmp dword [rsp + 4], 0
    jne .do_tgrad
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; s
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; h
    mov rdi, rbx
    mov esi, [rsp + 16]
    mov edx, F32_INV64
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 20]
    mov edx, F32_HALF
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FADD
    mov edx, r15d
    movzx ecx, byte [r13 + SZ_VAL + VAL_R]
    mov r8d, [rsp + 20]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r15d
    mov ecx, r15d
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FADD
    lea edx, [r15 + 1]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R + 1]
    mov r8d, [rsp + 20]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    lea edx, [r15 + 1]
    mov ecx, edx
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 24], eax         ; z
    mov rdi, rbx
    mov esi, eax
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_TEX2D_TXL
    mov edx, [rsp + 12]
    mov ecx, r15d
    mov r8d, [rsp + 24]
    mov r9d, [rsp + 8]
    call se_tex
    jmp .tf_out
.do_tgrad:
    mov rdi, rbx
    mov rsi, OP_MOV
    mov edx, r15d
    movzx ecx, byte [r13 + SZ_VAL + VAL_R]
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_MOV
    lea edx, [r15 + 1]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R + 1]
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_TEX2D_LOD
    mov edx, [rsp + 12]
    mov ecx, r15d
    xor r8d, r8d
    mov r9d, [rsp + 8]
    call se_tex
.tf_out:
    mov byte [r14 + VAL_TYPE], 4
    mov edx, [rsp + 12]
    xor ecx, ecx
.tf_lp:
    cmp ecx, 4
    jge .ret1
    lea eax, [rdx + rcx]
    mov [r14 + VAL_R + rcx], al
    inc ecx
    jmp .tf_lp
.c_mat:
    cmp dword [rsp], 1
    jne .ret0
    cmp byte [r13 + VAL_ISMAT], 0
    je .c_sc
    mov rdi, r12
    lea rsi, [k_m_trans]
    call PLT.strcmp
    test eax, eax
    jz .do_mat
    mov rdi, r12
    lea rsi, [k_m_inv]
    call PLT.strcmp
    test eax, eax
    jnz .c_sc
.do_mat:
    mov r15d, 4
    cmp byte [r13 + VAL_TYPE], FSC_TY_MAT4
    je .md_ok
    mov r15d, 3
    cmp byte [r13 + VAL_TYPE], FSC_TY_MAT3
    je .md_ok
    mov r15d, 2
.md_ok:
    mov qword [rsp + 68], 0
    mov qword [rsp + 76], 0
    mov rdi, rbx
    mov rsi, r13
    mov edx, r15d
    lea rcx, [rsp + 68]
    call v5m_mat_load_regs
    test eax, eax
    jnz .ret0
    mov al, [r13 + VAL_TYPE]
    mov [r14 + VAL_TYPE], al
    mov byte [r14 + VAL_ISMAT], 2
    cmp byte [r12], 't'
    je .m_trans
    cmp r15d, 2
    jne .m_trans
    ; 2x2 exact inverse
    xor ecx, ecx
.mi_al:
    cmp ecx, 8
    jge .mi_em
    push rcx
    sub rsp, 8
    mov rdi, rbx
    call PLT.fsc_alloc_r
    add rsp, 8
    pop rcx
    mov [rsp + 4 + rcx * 4], eax ; ad,bc,det,id,r0,r1,r2,r3
    inc ecx
    jmp .mi_al

include 'fermi_glsl_v5_math_p5_s2.inc'

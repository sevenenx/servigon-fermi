; =============================================================================
; fermi_glsl_builtin_p4.inc - fsc_emit_builtin (texture*, pow, min/max, clamp,
;                             mix, step, smoothstep, v5 fallback, scalar SFU)
; =============================================================================

.c_tex:
    mov eax, [rsp]
    cmp eax, 2
    je .tx_nm
    cmp eax, 3
    jne .c_pow
.tx_nm:
    mov rdi, r12
    lea rsi, [k_b_tex2d]
    call PLT.strcmp
    test eax, eax
    jz .do_tex
    mov rdi, r12
    lea rsi, [k_b_tex]
    call PLT.strcmp
    test eax, eax
    jz .do_tex
    mov rdi, r12
    lea rsi, [k_b_texcube]
    call PLT.strcmp
    test eax, eax
    jz .do_tex
    mov rdi, r12
    lea rsi, [k_b_sh2d]
    call PLT.strcmp
    test eax, eax
    jz .do_tex
    mov rdi, r12
    lea rsi, [k_b_texlod]
    call PLT.strcmp
    test eax, eax
    jnz .c_pow
.do_tex:
    movzx eax, word [r13 + VAL_CBOFF]
    and eax, 7
    mov [rsp + 8], eax          ; unit
    mov rdi, rbx
    mov esi, 4
    call PLT.fsc_alloc_r_aligned
    mov [rsp + 12], eax         ; d4
    mov rdi, r12
    lea rsi, [k_b_texcube]
    call PLT.strcmp
    test eax, eax
    jz .tx_cube
    cmp byte [r13 + VAL_TYPE], FSC_TY_SAMPCUBE
    je .tx_cube
    mov rdi, r12
    lea rsi, [k_b_sh2d]
    call PLT.strcmp
    mov [rsp + 20], eax         ; 0 if shadow2D
    test eax, eax
    jz .tx_sh
    cmp byte [r13 + VAL_TYPE], FSC_TY_SAMPSHADOW
    je .tx_sh
    cmp dword [rsp], 3
    jne .tx_lod
    mov rdi, r12
    lea rsi, [k_b_texlod]
    call PLT.strcmp
    test eax, eax
    jnz .tx_lod
    ; textureLod(s, uv, lod)
    mov rdi, rbx
    mov esi, 2
    call PLT.fsc_alloc_r_aligned
    mov r15d, eax               ; uv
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
    mov rsi, OP_TEX2D_TXL
    mov edx, [rsp + 12]
    mov ecx, r15d
    movzx r8d, byte [r13 + SZ_VAL * 2 + VAL_R]
    mov r9d, [rsp + 8]
    call se_tex
    mov byte [r14 + VAL_TYPE], 4
    jmp .tx_fill
.tx_cube:
    mov rdi, rbx
    mov esi, 4
    call PLT.fsc_alloc_r_aligned
    mov r15d, eax               ; dr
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
    mov rsi, OP_MOV
    lea edx, [r15 + 2]
    movzx ecx, byte [r13 + SZ_VAL + VAL_R + 2]
    call se_ds26
    mov rdi, rbx
    lea esi, [r15 + 3]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_TEXCUBE
    mov edx, [rsp + 12]
    mov ecx, r15d
    xor r8d, r8d
    mov r9d, [rsp + 8]
    call se_tex
    mov byte [r14 + VAL_TYPE], 4
    jmp .tx_fill
.tx_sh:
    mov rdi, rbx
    mov esi, 2
    call PLT.fsc_alloc_r_aligned
    mov r15d, eax               ; uv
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
    mov rsi, OP_TEX2D_SHADOW
    mov edx, [rsp + 12]
    mov ecx, r15d
    movzx r8d, byte [r13 + SZ_VAL + VAL_R + 2]
    mov r9d, [rsp + 8]
    call se_tex
    mov al, 1
    cmp dword [rsp + 20], 0
    jne .sh_ty
    mov al, 4
.sh_ty:
    mov [r14 + VAL_TYPE], al
    jmp .tx_fill
.tx_lod:
    mov rdi, rbx
    mov esi, 2
    call PLT.fsc_alloc_r_aligned
    mov r15d, eax               ; uv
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
    mov byte [r14 + VAL_TYPE], 4
.tx_fill:
    xor ecx, ecx
    mov edx, [rsp + 12]
.tx_flp:
    movzx eax, byte [r14 + VAL_TYPE]
    cmp ecx, eax
    jge .done
    lea eax, [rdx + rcx]
    mov [r14 + VAL_R + rcx], al
    inc ecx
    jmp .tx_flp

include 'fermi_glsl_builtin_p5.inc'

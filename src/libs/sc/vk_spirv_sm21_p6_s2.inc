; vk_spirv_sm21_p6_s2.inc (continuation of vk_spirv_sm21_p6.inc)
.e31:
    cmp eax, 31
    jne .e26
    mov esi, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP4], esi
    mov rdi, OP_MUFU
    mov edx, [rbx + ST_TMP1]
    mov ecx, 5
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_MUFU
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP4]
    mov ecx, 4
    call sp_dab
    jmp .b_em
.e26:
    cmp eax, 26
    jne .e37
    cmp r15d, 7
    jb .e1
    mov ecx, [rbx + ST_NEXTR]
    mov [rbx + ST_TMP4], ecx    ; t
    inc ecx
    mov [rbx + ST_TMP5], ecx    ; p (reuse TMP5)
    inc ecx
    mov [rbx + ST_NEXTR], ecx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 24]
    lea rdx, [rbx + ST_TMP2]    ; rb
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, OP_MUFU
    mov esi, [rbx + ST_TMP4]
    mov edx, [rbx + ST_TMP1]
    mov ecx, 3
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_FMUL
    mov esi, [rbx + ST_TMP4]
    mov edx, esi
    mov ecx, [rbx + ST_TMP2]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_PREEX2
    mov esi, [rbx + ST_TMP5]
    mov edx, [rbx + ST_TMP4]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_MUFU
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP5]
    mov ecx, 2
    call sp_dab
    jmp .b_em
.e37:
    cmp eax, 37
    je .e_mm
    cmp eax, 40
    jne .e43
.e_mm:
    cmp r15d, 7
    jb .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 24]
    lea rdx, [rbx + ST_TMP2]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, OP_FMIN
    mov rax, OP_FMAX
    cmp dword [rbx + ST_TMP5], 40
    cmove rdi, rax
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP2]
    call sp_dab
    jmp .b_em
.e43:
    cmp eax, 43
    je .e_3a
    cmp eax, 46
    je .e_3a
    cmp eax, 50
    jne .e1
    cmp r15d, 8
    jb .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 24]
    lea rdx, [rbx + ST_TMP2]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 28]
    lea rdx, [rbx + ST_TMP4]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, OP_FFMA
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP2]
    mov r8d, [rbx + ST_TMP4]
    call sp_dabc
    jmp .b_em
.e_3a:
    cmp r15d, 8
    jb .e1
    mov ecx, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP4], ecx    ; t (allocated BEFORE ENSURE_REG!)
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 24]
    lea rdx, [rbx + ST_TMP2]    ; rb
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 28]
    lea rdx, [rbx + 8368]       ; rc
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    cmp dword [rbx + ST_TMP5], 43
    jne .e46
    mov rdi, OP_FMAX
    mov esi, [rbx + ST_TMP4]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP2]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_FMIN
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP4]
    mov ecx, [rbx + 8368]
    call sp_dab
    jmp .b_em
.e46:
    mov rdi, OP_FSUB
    mov esi, [rbx + ST_TMP4]
    mov edx, [rbx + ST_TMP2]
    mov ecx, [rbx + ST_TMP1]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_FFMA
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP4]
    mov ecx, [rbx + 8368]
    mov r8d, [rbx + ST_TMP1]
    call sp_dabc
    jmp .b_em
.p2_nx:
    add r14, r15
    jmp .p2_lp

include 'vk_spirv_sm21_p6_s3.inc'

; =============================================================================
; vk_spirv_sm21_p6.inc - unary, select, cmp, ExtInst, fixups & fsc_compile_spirv
; =============================================================================

.o_un:
    cmp eax, 110
    je .do_un
    cmp eax, 111
    je .do_un
    cmp eax, 127
    jne .o169
.do_un:
    cmp r15d, 4
    jb .p2_nx
    mov [rbx + ST_TMP5], eax
    mov ecx, [r12 + r14 * 4 + 8]
    mov [rbx + ST_TMP0], ecx
    mov edx, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP3], edx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    lea rdx, [rbx + ST_TMP1]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov eax, [rbx + ST_TMP5]
    cmp eax, 127
    jne .un_c
    mov rdi, OP_FNEG
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    xor ecx, ecx
    call sp_dab
    jmp .b_em
.un_c:
    mov rdi, OP_I2F_S32
    mov rcx, OP_F2I_S32
    cmp eax, 110
    cmove rdi, rcx
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    call sp_ds26
    jmp .b_em
.o169:
    cmp eax, 169
    jne .o_cmp
    cmp r15d, 6
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    mov [rbx + ST_TMP0], ecx
    mov edx, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP3], edx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 16]
    lea rdx, [rbx + ST_TMP1]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 20]
    lea rdx, [rbx + ST_TMP2]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, OP_SELP
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP2]
    xor r8d, r8d
    call sp_dabc
    jmp .b_em
.o_cmp:
    cmp eax, 170
    jb .o12
    cmp eax, 190
    ja .o12
    cmp r15d, 5
    jb .p2_nx
    mov edi, eax
    lea rsi, [rbx + ST_TMP5]    ; is_i
    call spv_cmp_code
    test eax, eax
    jz .p2_nx
    mov [rbx + ST_TMP0], eax    ; cc
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    lea rdx, [rbx + ST_TMP1]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 16]
    lea rdx, [rbx + ST_TMP2]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, OP_FSETP
    mov rax, OP_ISETP
    cmp dword [rbx + ST_TMP5], 0
    cmovne rdi, rax
    mov esi, [rbx + ST_TMP0]
    xor edx, edx
    mov ecx, [rbx + ST_TMP1]
    mov r8d, [rbx + ST_TMP2]
    call sp_setp
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o12:
    cmp eax, 12
    jne .p2_nx
    cmp r15d, 6
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    mov [rbx + ST_TMP0], ecx    ; rid
    mov edx, [r12 + r14 * 4 + 16]
    mov [rbx + ST_TMP5], edx    ; ext
    mov eax, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP3], eax    ; rd
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 20]
    lea rdx, [rbx + ST_TMP1]    ; ra
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov eax, [rbx + ST_TMP5]
    cmp eax, 4
    jne .e13
    mov rdi, OP_FABS
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    xor ecx, ecx
    call sp_dab
    jmp .b_em
.e13:
    cmp eax, 13
    je .e_sc
    cmp eax, 14
    jne .e32
.e_sc:
    mov esi, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP4], esi
    mov rdi, OP_PRESIN
    mov edx, [rbx + ST_TMP1]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    xor ecx, ecx
    cmp dword [rbx + ST_TMP5], 13
    sete cl
    mov rdi, OP_MUFU
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP4]
    call sp_dab
    jmp .b_em
.e32:
    cmp eax, 32
    jne .e31
    mov rdi, OP_MUFU
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, 5
    call sp_dab
    jmp .b_em

include 'vk_spirv_sm21_p6_s2.inc'

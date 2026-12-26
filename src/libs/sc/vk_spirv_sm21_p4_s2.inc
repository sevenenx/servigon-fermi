; vk_spirv_sm21_p4_s2.inc (continuation of vk_spirv_sm21_p4.inc)
.ld_p2:
    cmp edi, 2
    jne .ld_p5
    lea ecx, [0x24 + rsi * 4]
    mov rdi, OP_LDC32
    mov esi, [rbx + ST_TMP1]
    xor edx, edx
    call sp_ldc
    jmp .ld_em
.ld_p5:
    cmp edi, 5
    jne .e1
    mov rdi, OP_MOV
    mov edx, esi
    mov esi, [rbx + ST_TMP1]
    call sp_ds26
.ld_em:
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_TMP0]
    mov eax, [rbx + ST_TMP1]
    mov dword [rbx + ST_IDS + rcx * 8], 4
    mov [rbx + ST_IDS + rcx * 8 + 4], eax
    jmp .p2_nx
.o62:
    cmp eax, 62
    jne .o248
    cmp r15d, 3
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4] ; ptr
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    mov [rbx + ST_TMP0], ecx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 8]
    lea rdx, [rbx + ST_TMP1]    ; rv
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_TMP0]
    mov edi, [rbx + ST_IDS + rcx * 8]
    mov esi, [rbx + ST_IDS + rcx * 8 + 4]
    cmp edi, 1
    jne .st_p5
    mov rdi, OP_LDC64
    mov ecx, esi
    shl ecx, 3
    mov esi, 4
    xor edx, edx
    call sp_ldc
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_IADD_CC
    mov esi, 4
    mov edx, 4
    mov ecx, 2
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_IADD_X
    mov esi, 5
    mov edx, 5
    mov ecx, 3
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_ST32
    mov esi, [rbx + ST_TMP1]
    mov edx, 4
    xor ecx, ecx
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.st_p5:
    cmp edi, 5
    jne .p2_nx
    mov rdi, OP_MOV
    mov edx, [rbx + ST_TMP1]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx

include 'vk_spirv_sm21_p5.inc'

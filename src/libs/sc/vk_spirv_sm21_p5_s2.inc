; vk_spirv_sm21_p5_s2.inc (continuation of vk_spirv_sm21_p5.inc)
.do_bin:
    cmp r15d, 5
    jb .p2_nx
    mov [rbx + ST_TMP5], eax    ; op
    mov ecx, [r12 + r14 * 4 + 8]
    mov [rbx + ST_TMP0], ecx    ; rid
    ; Allocate rd BEFORE ENSURE_REG (exact C order!)
    mov edx, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP3], edx    ; rd
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    lea rdx, [rbx + ST_TMP1]    ; ra
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 16]
    lea rdx, [rbx + ST_TMP2]    ; rb
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov eax, [rbx + ST_TMP5]
    cmp eax, 128
    jne .b_129
    mov rdi, OP_IADD
    jmp .b_3
.b_129:
    cmp eax, 129
    jne .b_131
    mov rdi, OP_FADD
    jmp .b_3
.b_131:
    cmp eax, 131
    jne .b_133
    mov rdi, OP_FSUB
    jmp .b_3
.b_133:
    cmp eax, 133
    jne .b_136
    mov rdi, OP_FMUL
.b_3:
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP2]
    call sp_dab
    jmp .b_em
.b_136:
    cmp eax, 136
    jne .b_lop
    mov esi, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP4], esi    ; t
    mov rdi, OP_MUFU
    mov edx, [rbx + ST_TMP2]
    mov ecx, 4
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_FMUL
    mov esi, [rbx + ST_TMP3]
    mov edx, [rbx + ST_TMP1]
    mov ecx, [rbx + ST_TMP4]
    call sp_dab
    jmp .b_em
.b_lop:
    mov ecx, 2
    cmp eax, 199
    jne .bl1
    xor ecx, ecx
    jmp .bl_g
.bl1:
    cmp eax, 197
    jne .bl_g
    mov ecx, 1
.bl_g:
    mov edi, [rbx + ST_TMP3]
    mov esi, [rbx + ST_TMP1]
    mov edx, [rbx + ST_TMP2]
    call sp_lop
.b_em:
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_TMP0]
    mov edx, [rbx + ST_TMP3]
    mov dword [rbx + ST_IDS + rcx * 8], 4
    mov [rbx + ST_IDS + rcx * 8 + 4], edx
    jmp .p2_nx

include 'vk_spirv_sm21_p6.inc'

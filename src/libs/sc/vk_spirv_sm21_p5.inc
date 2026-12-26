; =============================================================================
; vk_spirv_sm21_p5.inc - vk_compile_spirv_to_sm21 (CFG, ALU, ExtInst) &
;                        fsc_compile_spirv
; =============================================================================

.o248:
    cmp eax, 248
    jne .o247
    cmp r15d, 2
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    cmp qword [rbx + ST_RETPC], 0
    jne .p2_nx
    mov [rbx + ST_CURLBL], ecx
    mov eax, [rbx + ST_N]
    mov [rbx + ST_LPOS + rcx * 4], eax
    cmp byte [rbx + ST_ISMRG + rcx], 0
    je .p2_nx
    mov rdi, rbx
    mov rsi, OP_NOP_S
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o247:
    cmp eax, 247
    jne .o246
    cmp r15d, 2
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    mov byte [rbx + ST_ISMRG + rcx], 1
    mov rdi, rbx
    mov esi, ecx
    mov edx, 1
    call spv_add_fix
    mov rdi, rbx
    mov rsi, OP_SSY
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o246:
    cmp eax, 246
    jne .o249
    cmp r15d, 2
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    mov byte [rbx + ST_ISMRG + rcx], 1
    jmp .p2_nx
.o249:
    cmp eax, 249
    jne .o250
    cmp r15d, 2
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    mov [rbx + ST_TMP0], ecx
    mov rdi, rbx
    call spv_emit_phi
    mov ecx, [rbx + ST_TMP0]
    cmp dword [rbx + ST_LPOS + rcx * 4], 0
    jge .b_go
    mov esi, [rbx + ST_LMERGE + rcx * 4]
    test esi, esi
    js .b_go
    mov byte [rbx + ST_ISMRG + rsi], 1
    mov rdi, rbx
    mov edx, 1
    call spv_add_fix
    mov rdi, rbx
    mov rsi, OP_SSY
    call spv_emit1
    test eax, eax
    jnz .e1
.b_go:
    mov rdi, rbx
    mov esi, [rbx + ST_TMP0]
    xor edx, edx
    call spv_add_fix
    mov rdi, rbx
    mov rsi, OP_BRA
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o250:
    cmp eax, 250
    jne .o224
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    mov edx, [r12 + r14 * 4 + 12]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    cmp edx, MAX_SPV_ID
    jae .p2_nx
    mov [rbx + ST_TMP0], ecx
    mov [rbx + ST_TMP1], edx
    mov rdi, rbx
    call spv_emit_phi
    mov rdi, rbx
    mov esi, [rbx + ST_TMP0]
    xor edx, edx
    call spv_add_fix
    mov rdi, rbx
    mov rsi, OP_BRA_P0
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, [rbx + ST_TMP1]
    xor edx, edx
    call spv_add_fix
    mov rdi, rbx
    mov rsi, OP_BRA
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o224:
    cmp eax, 224
    jne .o225
    mov rdi, rbx
    mov rsi, OP_BAR_SYNC
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o225:
    cmp eax, 225
    jne .o124
    mov rdi, rbx
    mov rsi, OP_MEMBAR_GL
    call spv_emit1
    test eax, eax
    jnz .e1
    jmp .p2_nx
.o124:
    cmp eax, 124
    jne .o_bin
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    mov [rbx + ST_TMP0], ecx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    lea rdx, [rbx + ST_TMP1]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_TMP0]
    mov edx, [rbx + ST_TMP1]
    mov dword [rbx + ST_IDS + rcx * 8], 4
    mov [rbx + ST_IDS + rcx * 8 + 4], edx
    jmp .p2_nx
.o_bin:
    cmp eax, 128
    je .do_bin
    cmp eax, 129
    je .do_bin
    cmp eax, 131
    je .do_bin
    cmp eax, 133
    je .do_bin
    cmp eax, 136
    je .do_bin
    cmp eax, 197
    jb .o_un
    cmp eax, 199
    ja .o_un

include 'vk_spirv_sm21_p5_s2.inc'

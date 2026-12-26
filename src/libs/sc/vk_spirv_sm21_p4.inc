; =============================================================================
; vk_spirv_sm21_p4.inc - vk_compile_spirv_to_sm21 (pass 2) & fsc_compile_spirv
; =============================================================================

.p2_lp:
    cmp r14, [rbx + ST_CURHI]
    jae .p2_done
    mov eax, [r12 + r14 * 4]
    mov r15d, eax
    shr r15d, 16                ; cnt
    and eax, 0xFFFF             ; op
    cmp eax, 57
    jne .o254
    cmp r15d, 4
    jb .p2_nx
    cmp dword [r12 + r14 * 4 + 8], MAX_SPV_ID
    jae .p2_nx
    cmp qword [rbx + ST_RETPC], 0
    jne .p2_nx
    lea rdi, [rbx + ST_V5]
    mov esi, [r12 + r14 * 4 + 12]
    call spv_find_fn
    test rax, rax
    jz .p2_nx
    mov r13, rax                ; cf
    xor ecx, ecx
    mov [rbx + ST_TMP0], ecx
.fc_p:
    mov ecx, [rbx + ST_TMP0]
    cmp ecx, [r13 + SFN_NP]
    jae .fc_go
    lea edx, [rcx + 4]
    cmp edx, r15d
    jae .fc_go
    lea rax, [r14 + rdx]
    mov esi, [r12 + rax * 4]
    mov rdi, rbx
    lea rdx, [rbx + ST_TMP1]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_TMP0]
    mov edx, [r13 + SFN_PAR + rcx * 4]
    mov edi, [rbx + ST_TMP1]
    mov dword [rbx + ST_IDS + rdx * 8], 4
    mov [rbx + ST_IDS + rdx * 8 + 4], edi
    inc dword [rbx + ST_TMP0]
    jmp .fc_p
.fc_go:
    lea rax, [r14 + r15]
    mov [rbx + ST_RETPC], rax
    mov eax, [r12 + r14 * 4 + 8]
    mov [rbx + ST_CALLRID], eax
    mov rax, [r13 + SFN_END]
    mov [rbx + ST_CURHI], rax
    mov r14, [r13 + SFN_START]
    jmp .p2_lp
.o254:
    cmp eax, 254
    jne .o59
    cmp r15d, 2
    jb .p2_nx
    cmp qword [rbx + ST_RETPC], 0
    je .p2_nx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 4]
    lea rdx, [rbx + ST_TMP0]
    call spv_ensure_reg
    test eax, eax
    jnz .e1
    mov ecx, [rbx + ST_CALLRID]
    mov edx, [rbx + ST_TMP0]
    mov dword [rbx + ST_IDS + rcx * 8], 4
    mov [rbx + ST_IDS + rcx * 8 + 4], edx
    mov r14, [rbx + ST_RETPC]
    mov qword [rbx + ST_RETPC], 0
    mov rax, [rbx + ST_PCHI]
    mov [rbx + ST_CURHI], rax
    jmp .p2_lp
.o59:
    cmp eax, 59
    jne .o65
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    cmp dword [r12 + r14 * 4 + 12], 7
    jne .p2_nx
    mov edx, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov dword [rbx + ST_IDS + rcx * 8], 5
    mov [rbx + ST_IDS + rcx * 8 + 4], edx
    jmp .p2_nx
.o65:
    cmp eax, 65
    je .do65
    cmp eax, 66
    jne .o61
.do65:
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    mov edx, [r12 + r14 * 4 + 12]
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    cmp edx, MAX_SPV_ID
    jae .p2_nx
    mov rax, [rbx + ST_IDS + rdx * 8]
    mov [rbx + ST_IDS + rcx * 8], rax
    cmp dword [rbx + ST_IDS + rdx * 8], 2
    jne .p2_nx
    mov edi, [r12 + r14 * 4 + 16]
    cmp edi, MAX_SPV_ID
    jae .p2_nx
    cmp dword [rbx + ST_IDS + rdi * 8], 3
    jne .p2_nx
    mov eax, [rbx + ST_IDS + rdi * 8 + 4]
    mov [rbx + ST_IDS + rcx * 8 + 4], eax
    jmp .p2_nx
.o61:
    cmp eax, 61
    jne .o62
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8] ; rid
    mov edx, [r12 + r14 * 4 + 12] ; ptr
    cmp ecx, MAX_SPV_ID
    jae .p2_nx
    cmp edx, MAX_SPV_ID
    jae .p2_nx
    mov [rbx + ST_TMP0], ecx
    mov eax, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_TMP1], eax    ; rd
    mov edi, [rbx + ST_IDS + rdx * 8]
    mov esi, [rbx + ST_IDS + rdx * 8 + 4]
    cmp edi, 1
    jne .ld_p2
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
    mov rdi, OP_LD32
    mov esi, [rbx + ST_TMP1]
    mov edx, 4
    xor ecx, ecx
    call sp_dab
    jmp .ld_em

include 'vk_spirv_sm21_p4_s2.inc'

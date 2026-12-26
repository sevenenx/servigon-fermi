; vk_spirv_sm21_p3_s2.inc (continuation of vk_spirv_sm21_p3.inc)
.p1_246:
    cmp eax, 246
    jne .p1_nx
    cmp r15d, 2
    jb .p1_nx
    mov edx, [rbx + ST_CURLBL]
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 4]
    cmp edi, MAX_SPV_ID
    jae .p1_nx
    mov [rbx + ST_LMERGE + rdx * 4], edi
.p1_nx:
    mov r14, rcx
    jmp .p1_lp
.p1_end:
    mov eax, [rbx + ST_STAGE]
    mov rdx, [rbx + ST_OUTSTG]
    mov [rdx], eax
    cmp eax, 5
    je .comp_go
    mov rdx, [rbx + ST_OUTN]
    mov qword [rdx], 0
    mov rdx, [rbx + ST_OUTGPR]
    mov dword [rdx], 32
    xor eax, eax
    jmp .ret
.comp_go:
    mov dword [rbx + ST_NEXTR], 10
    xor ecx, ecx
.phi_al:
    cmp ecx, [rbx + ST_V5 + TBL_NPHI]
    jge .prol
    imul rdx, rcx, SZ_PHI
    mov eax, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov [rbx + ST_V5 + TBL_PHIS + rdx + PHI_REG], eax
    mov edi, [rbx + ST_V5 + TBL_PHIS + rdx + PHI_RES]
    cmp edi, MAX_SPV_ID
    jae .phi_nx
    mov dword [rbx + ST_IDS + rdi * 8], 4
    mov [rbx + ST_IDS + rdi * 8 + 4], eax
.phi_nx:
    inc ecx
    jmp .phi_al
.prol:
    ; Emit 9 compute prologue insns
    mov rdi, OP_S2R
    xor esi, esi
    mov edx, 0x25
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_S2R
    mov esi, 1
    mov edx, 0x29
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_S2R
    mov esi, 2
    mov edx, 0x21
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_IMAD
    xor esi, esi
    xor edx, edx
    mov ecx, 1
    mov r8d, 2
    call sp_dabc
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_LDC32
    mov esi, 1
    xor edx, edx
    mov ecx, 0x20
    call sp_ldc
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_ISETP
    mov esi, 6
    xor edx, edx
    xor ecx, ecx
    mov r8d, 1
    call sp_setp
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov rsi, OP_EXIT_P
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_SHL
    mov esi, 2
    xor edx, edx
    mov ecx, 2
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, OP_SHR
    mov esi, 3
    xor edx, edx
    mov ecx, 30
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call spv_emit1
    test eax, eax
    jnz .e1
    ; Setup pc_lo, pc_hi, cur_hi, ret_pc
    mov r14, 5
    mov [rbx + ST_PCHI], r13
    mov esi, [rbx + ST_EFN]
    test esi, esi
    jz .p2_init
    lea rdi, [rbx + ST_V5]
    call spv_find_fn
    test rax, rax
    jz .p2_init
    mov r14, [rax + SFN_START]
    mov rcx, [rax + SFN_END]
    mov [rbx + ST_PCHI], rcx
.p2_init:
    mov rax, [rbx + ST_PCHI]
    mov [rbx + ST_CURHI], rax
    mov qword [rbx + ST_RETPC], 0
    mov dword [rbx + ST_CURLBL], 0
    mov dword [rbx + ST_CALLRID], 0

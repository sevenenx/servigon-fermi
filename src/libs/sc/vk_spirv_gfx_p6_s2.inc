; vk_spirv_gfx_p6_s2.inc (continuation of vk_spirv_gfx_p6.inc)
.gb_lp:
    cmp ecx, [rbx + GF_T4]
    jae .p2_nx
    push rcx
    sub rsp, 8
    mov rdi, rbx
    call sg_reg_f
    mov rcx, [rsp + 8]
    mov edx, [rbx + GF_T1]
    imul r8, rdx, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov [r8 + SGID_R + rcx], al
    mov esi, eax                ; rd
    mov edx, [rbx + GF_T2]
    imul r9, rdx, SZ_SGID
    add r9, [rbx + GF_IDS]
    xor eax, eax
    cmp byte [r9 + SGID_NCOMP], 1
    cmovne eax, ecx
    movzx edx, byte [r9 + SGID_R + rax] ; ra
    mov eax, [rbx + GF_T3]
    imul r10, rax, SZ_SGID
    add r10, [rbx + GF_IDS]
    xor eax, eax
    cmp byte [r10 + SGID_NCOMP], 1
    cmovne eax, ecx
    movzx ecx, byte [r10 + SGID_R + rax] ; rb
    mov eax, [rbx + GF_T0]
    cmp eax, 129
    jne .gb_131
    mov rdi, OP_FADD
    call sp_dab
    jmp .gb_em
.gb_131:
    cmp eax, 131
    jne .gb_136
    mov rdi, OP_FSUB
    call sp_dab
    jmp .gb_em
.gb_136:
    cmp eax, 136
    jne .gb_198
    mov r8d, [rbx + GF_T5]
    test r8d, r8d
    jnz .gb_dm
    push rsi
    push rdx
    push rcx
    sub rsp, 8
    mov rdi, rbx
    call sg_reg_f
    mov r8d, eax
    mov rdi, OP_MUFU
    mov esi, r8d
    mov edx, [rsp + 8]
    mov ecx, 4
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    push r8
    sub rsp, 8
    call sg_emit_f
    add rsp, 8
    pop r8
    add rsp, 8
    pop rcx
    pop rdx
    pop rsi
.gb_dm:
    mov rdi, OP_FMUL
    mov ecx, r8d
    call sp_dab
    jmp .gb_em
.gb_198:
    cmp eax, 198
    jne .gb_199
    mov edi, esi
    mov esi, edx
    mov edx, ecx
    mov ecx, 2
    call sp_lop
    jmp .gb_em
.gb_199:
    cmp eax, 199
    jne .gb_mul
    mov edi, esi
    mov esi, edx
    mov edx, ecx
    xor ecx, ecx
    call sp_lop
    jmp .gb_em
.gb_mul:
    mov rdi, OP_FMUL
    call sp_dab
.gb_em:
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    add rsp, 8
    pop rcx
    inc ecx
    jmp .gb_lp
.g148:
    cmp eax, 148
    jne .g_tex
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], ecx      ; rid
    mov eax, [r12 + r14 * 4 + 12]
    mov [rbx + GF_T1], eax      ; aid
    mov eax, [r12 + r14 * 4 + 16]
    mov [rbx + GF_T2], eax      ; bid
    mov rdi, rbx
    call sg_reg_f
    mov [rbx + GF_T3], eax      ; d
    mov eax, [rbx + GF_T1]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov eax, [rbx + GF_T2]
    imul r10, rax, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov rdi, OP_FMUL
    mov esi, [rbx + GF_T3]
    movzx edx, byte [r9 + SGID_R]
    movzx ecx, byte [r10 + SGID_R]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov dword [rbx + GF_T4], 1
.dt_lp:
    mov eax, [rbx + GF_T1]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    movzx ecx, byte [r9 + SGID_NCOMP]
    mov eax, [rbx + GF_T4]
    cmp eax, ecx
    jae .dt_st
    mov edx, [rbx + GF_T2]
    imul r10, rdx, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov rdi, OP_FFMA
    mov esi, [rbx + GF_T3]
    movzx edx, byte [r9 + SGID_R + rax]
    movzx ecx, byte [r10 + SGID_R + rax]
    mov r8d, [rbx + GF_T3]
    call sp_dabc
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc dword [rbx + GF_T4]
    jmp .dt_lp
.dt_st:
    mov eax, [rbx + GF_T0]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    mov byte [r8 + SGID_NCOMP], 1
    mov al, [rbx + GF_T3]
    mov [r8 + SGID_R], al
    jmp .p2_nx
.g_tex:
    cmp eax, 87
    je .do_gtex
    cmp eax, 88
    je .do_gtex
    cmp eax, 89
    je .do_gtex
    cmp eax, 95
    jne .g12

include 'vk_spirv_gfx_p6_s3.inc'

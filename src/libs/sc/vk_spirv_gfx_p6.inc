; =============================================================================
; vk_spirv_gfx_p6.inc - matmul, binop, dot, tex, ext, epilogue & SPHv2
; =============================================================================

.g145:
    cmp eax, 145
    jne .g_bin
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], ecx      ; rid
    mov eax, [r12 + r14 * 4 + 12]
    mov [rbx + GF_T1], eax      ; mid
    mov eax, [r12 + r14 * 4 + 16]
    mov [rbx + GF_T2], eax      ; vid
    mov rdi, rbx
    call sg_reg_f
    mov [rbx + GF_T3], eax      ; t
    mov eax, [rbx + GF_T0]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    mov byte [r8 + SGID_NCOMP], 4
    mov dword [rbx + GF_T4], 0  ; row = 0
.mm_r:
    cmp dword [rbx + GF_T4], 4
    jae .p2_nx
    mov rdi, rbx
    call sg_reg_f
    mov [rbx + GF_T5], eax      ; acc
    mov eax, [rbx + GF_T1]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]      ; mid
    movzx ecx, word [r9 + SGID_SLOT]
    mov edx, [rbx + GF_T4]
    shl edx, 4
    add ecx, edx                ; rb
    mov rdi, OP_LDC32_BANK
    mov esi, [rbx + GF_T3]
    movzx edx, byte [r9 + SGID_BANK]
    call sp_ldc
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov eax, [rbx + GF_T2]
    imul r10, rax, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov rdi, OP_FMUL
    mov esi, [rbx + GF_T5]
    mov edx, [rbx + GF_T3]
    movzx ecx, byte [r10 + SGID_R]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov ecx, 1                  ; col = 1
.mm_c:
    cmp ecx, 4
    jae .mm_rs
    push rcx
    sub rsp, 8
    mov eax, [rbx + GF_T1]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    movzx eax, word [r9 + SGID_SLOT]
    mov edx, [rbx + GF_T4]
    shl edx, 4
    add eax, edx
    lea ecx, [rax + rcx * 4]
    mov rdi, OP_LDC32_BANK
    mov esi, [rbx + GF_T3]
    movzx edx, byte [r9 + SGID_BANK]
    call sp_ldc
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rcx, [rsp + 8]
    mov eax, [rbx + GF_T2]
    imul r10, rax, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov rdi, OP_FFMA
    mov esi, [rbx + GF_T5]
    mov edx, [rbx + GF_T3]
    movzx ecx, byte [r10 + SGID_R + rcx]
    mov r8d, [rbx + GF_T5]
    call sp_dabc
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    add rsp, 8
    pop rcx
    inc ecx
    jmp .mm_c
.mm_rs:
    mov eax, [rbx + GF_T0]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov ecx, [rbx + GF_T4]
    mov al, [rbx + GF_T5]
    mov [r8 + SGID_R + rcx], al
    inc dword [rbx + GF_T4]
    jmp .mm_r
.g_bin:
    cmp eax, 129
    je .do_gbin
    cmp eax, 131
    je .do_gbin
    cmp eax, 133
    je .do_gbin
    cmp eax, 136
    je .do_gbin
    cmp eax, 142
    je .do_gbin
    cmp eax, 198
    je .do_gbin
    cmp eax, 199
    jne .g148
.do_gbin:
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], eax      ; op
    mov [rbx + GF_T1], ecx      ; rid
    mov edx, [r12 + r14 * 4 + 12]
    mov [rbx + GF_T2], edx      ; aid
    mov edx, [r12 + r14 * 4 + 16]
    mov [rbx + GF_T3], edx      ; bid
    mov rdi, rbx
    mov esi, [rbx + GF_T2]
    call sg_ensure_val_f
    mov rdi, rbx
    mov esi, [rbx + GF_T3]
    call sg_ensure_val_f
    mov eax, [rbx + GF_T1]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov eax, [rbx + GF_T2]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov eax, [rbx + GF_T3]
    imul r10, rax, SZ_SGID
    add r10, [rbx + GF_IDS]
    movzx eax, byte [r9 + SGID_NCOMP]
    movzx ecx, byte [r10 + SGID_NCOMP]
    cmp eax, ecx
    cmovb eax, ecx
    mov byte [r8 + SGID_KIND], 6
    mov [r8 + SGID_NCOMP], al
    mov [rbx + GF_T4], eax      ; nc
    mov dword [rbx + GF_T5], 0  ; s_rcp = 0
    cmp dword [rbx + GF_T0], 136
    jne .gb_lp0
    cmp byte [r10 + SGID_NCOMP], 1
    jne .gb_lp0
    mov rdi, rbx
    call sg_reg_f
    mov [rbx + GF_T5], eax
    mov ecx, [rbx + GF_T3]
    imul r10, rcx, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov rdi, OP_MUFU
    mov esi, eax
    movzx edx, byte [r10 + SGID_R]
    mov ecx, 4
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
.gb_lp0:
    xor ecx, ecx                ; i = 0

include 'vk_spirv_gfx_p6_s2.inc'

; vk_spirv_gfx_p4_s2.inc (continuation of vk_spirv_gfx_p4.inc)
.g61_io:
    movzx edx, word [r9 + SGID_SLOT]
    shl edx, 4
    lea edx, [0x80 + rdx + rcx * 4]
    cmp dword [rbx + GF_STAGE], FSC_STAGE_VP
    jne .g61_fp
    mov rdi, OP_ALD32
    xor ecx, ecx
    call sp_attr
    jmp .g61_em
.g61_fp:
    mov rdi, OP_IPA_MUL
    mov ecx, [rbx + GF_WREG]
    call sp_attr
    jmp .g61_em
.g61_u:
    cmp edx, 4
    jne .g61_nx
    movzx edx, byte [r9 + SGID_BANK]
    movzx eax, word [r9 + SGID_SLOT]
    lea ecx, [rax + rcx * 4]
    mov rdi, OP_LDC32_BANK
    call sp_ldc
.g61_em:
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
.g61_nx:
    inc dword [rbx + GF_T1]
    jmp .g61_lp
.g61_dn:
    pop r9
    pop r8
    jmp .p2_nx
.g62:
    cmp eax, 62
    jne .g79
    cmp r15d, 3
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 4]
    mov edx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    cmp edx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], ecx
    mov [rbx + GF_T1], edx
    mov rdi, rbx
    mov esi, edx
    call sg_ensure_val_f
    mov ecx, [rbx + GF_T0]
    mov edx, [rbx + GF_T1]
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]      ; pv
    imul r9, rdx, SZ_SGID
    add r9, [rbx + GF_IDS]      ; vv
    cmp byte [r8 + SGID_KIND], 2
    jne .p2_nx
    mov dword [rbx + GF_T2], 0
    push r8
    push r9
.g62_lp:
    mov r8, [rsp + 8]
    mov r9, [rsp]
    mov eax, [rbx + GF_T2]
    movzx ecx, byte [r9 + SGID_NCOMP]
    cmp eax, ecx
    jae .g62_dn
    cmp eax, 4
    jae .g62_dn
    cmp dword [rbx + GF_STAGE], FSC_STAGE_VP
    jne .g62_fp
    movzx edx, word [r8 + SGID_SLOT]
    cmp edx, 0xFFFF
    jne .g62_v
    mov edx, 0x70
    jmp .g62_vo
.g62_v:
    shl edx, 4
    add edx, 0x80
.g62_vo:
    lea edx, [rdx + rax * 4]
    mov rdi, OP_AST32
    xor esi, esi
    movzx ecx, byte [r9 + SGID_R + rax]
    call sp_attr
    jmp .g62_em
.g62_fp:
    cmp dword [rbx + GF_STAGE], FSC_STAGE_FP
    jne .g62_nx
    mov rdi, OP_MOV
    mov esi, eax
    movzx edx, byte [r9 + SGID_R + rax]
    call sp_ds26
.g62_em:
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
.g62_nx:
    inc dword [rbx + GF_T2]
    jmp .g62_lp
.g62_dn:
    pop r9
    pop r8
    jmp .p2_nx

include 'vk_spirv_gfx_p5.inc'

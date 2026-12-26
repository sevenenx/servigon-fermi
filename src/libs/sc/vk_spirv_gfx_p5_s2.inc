; vk_spirv_gfx_p5_s2.inc (continuation of vk_spirv_gfx_p5.inc)
.do_gun:
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], eax      ; op
    mov [rbx + GF_T1], ecx      ; rid
    mov edx, [r12 + r14 * 4 + 12]
    mov [rbx + GF_T2], edx      ; aid
    mov rdi, rbx
    mov esi, edx
    call sg_ensure_val_f
    mov eax, [rbx + GF_T1]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov eax, [rbx + GF_T2]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    movzx ecx, byte [r9 + SGID_NCOMP]
    mov [r8 + SGID_NCOMP], cl
    mov [rbx + GF_T3], ecx      ; nc
    mov dword [rbx + GF_T4], 0  ; i
    push r8
    push r9
.gun_lp:
    mov eax, [rbx + GF_T4]
    cmp eax, [rbx + GF_T3]
    jae .gun_dn
    mov rdi, rbx
    call sg_reg_f
    mov r8, [rsp + 8]
    mov r9, [rsp]
    mov ecx, [rbx + GF_T4]
    mov [r8 + SGID_R + rcx], al
    mov esi, eax
    movzx edx, byte [r9 + SGID_R + rcx]
    mov eax, [rbx + GF_T0]
    cmp eax, 127
    jne .gun_c
    mov rdi, OP_FNEG
    xor ecx, ecx
    call sp_dab
    jmp .gun_em
.gun_c:
    mov rdi, OP_I2F_S32
    mov rcx, OP_F2I_S32
    cmp eax, 110
    cmove rdi, rcx
    call sp_ds26
.gun_em:
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc dword [rbx + GF_T4]
    jmp .gun_lp
.gun_dn:
    pop r9
    pop r8
    jmp .p2_nx

include 'vk_spirv_gfx_p6.inc'

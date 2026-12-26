; =============================================================================
; vk_fermi_cmd_p6.inc - Command Buffer Executor (Part 2a: Direct & Legacy Draws)
; =============================================================================
.c_draw:
    cmp eax, VK_OP_DRAW_IDX
    je .do_dr
    cmp eax, VK_OP_DRAW
    jne .c_dind
.do_dr:
    mov r15, [rsp + EC_PIPE]
    test r15, r15
    jz .chk_leg_dr
    cmp dword [r15 + VKP_HAS_CGFX], 0
    je .chk_leg_dr
    mov edx, [rsp + EC_NADV]
    cmp edx, 16
    jae .chk_leg_dr
    imul rcx, rdx, 192
    mov rdi, [rsp + EC_HEAP]
    lea rdi, [rdi + EH_CUST_CB + rcx]
    lea rsi, [rsp + EC_PCONST]
    mov ecx, 24
    rep movsq
    cmp dword [r15 + VKP_IS_ADV], 0
    jne .dr_adv
    mov rcx, [rsp + EC_DS]
    test rcx, rcx
    jz .dr_i2
    mov edi, [rcx + VKDS_HAS_UBO]
    or edi, [rcx + VKDS_HAS_IMG]
    jnz .dr_adv
.dr_i2:
    cmp dword [r13 + VKR_U2], 1
    jbe .dr_fill
.dr_adv:
    mov dword [rsp + EC_USE_ADV], 1
.dr_fill:
    mov ecx, [rsp + EC_VB_SZ]
    mov [rsp + 0], rcx
    mov rcx, [rsp + EC_IB_VA]
    mov [rsp + 8], rcx
    mov ecx, [rsp + EC_IB_SZ]
    mov [rsp + 16], rcx
    cmp eax, VK_OP_DRAW_IDX
    jne .dr_nonidx
    mov ecx, [r13 + VKR_U0]
    mov [rsp + 24], rcx         ; icnt
    mov ecx, [r13 + VKR_U1]
    mov [rsp + 32], rcx         ; fidx
    mov qword [rsp + 48], 0     ; fvtx
    mov qword [rsp + 56], 0     ; vcnt
    jmp .dr_tail
.dr_nonidx:
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov ecx, [r13 + VKR_U1]
    mov [rsp + 48], rcx         ; fvtx
    mov ecx, [r13 + VKR_U0]
    mov [rsp + 56], rcx         ; vcnt
.dr_tail:
    mov ecx, [r13 + VKR_U2]
    mov [rsp + 40], rcx         ; inst
    mov ecx, [rsp + EC_DFLAGS]
    mov [rsp + 64], rcx
    mov ecx, [rsp + EC_DCMP]
    mov [rsp + 72], rcx
    mov eax, [rsp + EC_NADV]
    imul rdx, rax, 192
    mov r8, [rsp + EC_HEAP]
    lea r8, [r8 + EH_CUST_CB + rdx]
    imul rdx, rax, SZ_FAD
    mov rsi, [rsp + EC_HEAP]
    lea rsi, [rsi + EH_ADRAWS + rdx]
    mov rdi, rbx
    mov rdx, r15
    mov rcx, [rsp + EC_DS]
    mov r9, [rsp + EC_VB_VA]
    call PLT.vk_fermi_fill_adv_draw
    inc dword [rsp + EC_NADV]
    jmp .nx
.chk_leg_dr:
    cmp eax, VK_OP_DRAW_IDX
    jne .nx
    mov edx, [rsp + EC_NOBJS]
    cmp edx, 16
    jae .nx
    inc dword [rsp + EC_NOBJS]
    imul rdx, rdx, SZ_F3O
    mov r15, [rsp + EC_HEAP]
    lea r15, [r15 + EH_OBJS + rdx]
    mov rdi, r15
    xor eax, eax
    mov ecx, SZ_F3O / 8
    rep stosq
    mov rax, [rsp + EC_VB_VA]
    mov [r15 + 0], rax
    mov eax, [rsp + EC_VB_SZ]
    mov [r15 + 8], eax
    mov rax, [rsp + EC_IB_VA]
    mov [r15 + 16], rax
    mov eax, [rsp + EC_IB_SZ]
    mov [r15 + 24], eax
    mov eax, [r13 + VKR_U0]
    mov [r15 + 28], eax
    lea rdi, [r15 + F3O_MVP]
    lea rsi, [rsp + EC_PCONST]
    mov ecx, 16                 ; 128B (mvp + model)
    rep movsq
    lea rdi, [r15 + F3O_AMB]
    lea rsi, [k_obj_mat]
    mov ecx, 5
    rep movsd
    mov eax, [rbx + VKD_DEF_TEX]
    mov [r15 + F3O_TEX], eax
    mov dword [r15 + F3O_FLAGS], 13
    jmp .nx

include 'vk_fermi_cmd_p6b.inc'

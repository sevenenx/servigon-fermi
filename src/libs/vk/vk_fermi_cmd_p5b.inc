; =============================================================================
; vk_fermi_cmd_p5b.inc - Command Buffer Executor (Part 1b: Query, BeginRP, VB/IB)
; =============================================================================
.c_rqp:
    cmp eax, VK_OP_RESET_QP
    jne .c_wts
    mov rdi, [r13 + VKR_PTR0]
    mov esi, [r13 + VKR_U0]
    mov edx, [r13 + VKR_U1]
    call PLT.vk_fermi_exec_reset_qp
    jmp .nx
.c_wts:
    cmp eax, VK_OP_WRITE_TS
    jne .c_brp
    mov rdi, rbx
    mov rsi, [r13 + VKR_PTR0]
    mov edx, [r13 + VKR_U0]
    call PLT.vk_fermi_exec_write_ts
    jmp .nx
.c_brp:
    cmp eax, VK_OP_BEGIN_RP
    jne .c_vb
    mov r15, [r13 + VKR_PTR0]
    mov [rsp + EC_FB], r15
    mov rax, [r13 + VKR_DATA]
    mov [rsp + EC_CLR4], rax
    mov rax, [r13 + VKR_DATA + 8]
    mov [rsp + EC_CLR4 + 8], rax
    mov dword [rsp + EC_NOBJS], 0
    mov dword [rsp + EC_NADV], 0
    xor ecx, ecx
    test r15, r15
    jz .brp_s
    mov eax, [r15 + VKFB_SHADOW]
    or eax, [r15 + VKFB_MSAA4]
    test eax, eax
    setnz cl
.brp_s:
    mov [rsp + EC_USE_ADV], ecx
    mov rdi, rbx
    mov esi, [r15 + VKFB_W]
    mov edx, [r15 + VKFB_H]
    call PLT.vk_fermi_ensure_3d
    test eax, eax
    jnz .err
    jmp .nx
.c_vb:
    cmp eax, VK_OP_BIND_VB
    jne .c_ib
    mov rcx, [r13 + VKR_PTR0]
    mov [rsp + EC_VB_VA], rcx
    mov ecx, [r13 + VKR_U0]
    mov [rsp + EC_VB_SZ], ecx
    jmp .nx
.c_ib:
    cmp eax, VK_OP_BIND_IB
    jne .c_draw
    mov rcx, [r13 + VKR_PTR0]
    mov [rsp + EC_IB_VA], rcx
    mov ecx, [r13 + VKR_U0]
    mov [rsp + EC_IB_SZ], ecx
    jmp .nx

include 'vk_fermi_cmd_p6.inc'

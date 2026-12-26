; vk_fermi_cmd_p7.inc - EndRP, Resolve/Blit/Copy, QueueSubmit & Device Lookup
.c_erp:
    cmp eax, VK_OP_END_RP
    jne .c_res
    mov r15, [rsp + EC_FB]
    test r15, r15
    jz .nx
    cmp dword [rbx + VKD_ST3D_READY], 0
    je .nx
    mov r8d, [rsp + EC_NADV]
    test r8d, r8d
    jz .erp_leg
    cmp dword [rsp + EC_USE_ADV], 0
    je .erp_cust
    mov rdi, rbx
    mov rsi, r15
    lea rdx, [rsp + EC_CLR4]
    mov rcx, [rsp + EC_HEAP]
    add rcx, EH_ADRAWS
    call PLT.vk_fermi_exec_adv_rp
    test eax, eax
    jnz .err
    jmp .nx
.erp_cust:
    mov r9, [rsp + EC_HEAP]
    xor edx, edx
.cpl_lp:
    cmp edx, r8d
    jae .cpl_go
    imul rax, rdx, SZ_FAD
    lea rsi, [r9 + rax + EH_ADRAWS]
    imul rax, rdx, SZ_F3D
    lea rdi, [r9 + rax + EH_LEG]
    mov ecx, SZ_F3D / 8
    rep movsq
    inc edx
    jmp .cpl_lp
.cpl_go:
    mov qword [rsp + 0], 1
    mov qword [rsp + 8], 0
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    lea rdx, [r9 + EH_LEG]
    mov ecx, [rsp + EC_NADV]
    lea r8, [rsp + EC_CLR4]
    mov r9d, 0x3D
    call PLT.fermi_3d_render_custom
    jmp .erp_dma
.erp_leg:
    lea rax, [rsp + EC_CLR4]
    mov [rsp + 0], rax
    mov qword [rsp + 8], 1
    mov qword [rsp + 16], 0
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov rdx, [rsp + EC_HEAP]
    add rdx, EH_OBJS
    mov ecx, [rsp + EC_NOBJS]
    lea r8, [k_def_lt]
    lea r9, [k_def_cm]
    call PLT.fermi_3d_render
.erp_dma:
    test eax, eax
    jnz .err
    mov rcx, [r15 + VKFB_COLOR]
    test rcx, rcx
    jz .nx
    mov rdx, [rcx + VKIM_VA]
    test rdx, rdx
    jz .nx
    mov eax, [r15 + VKFB_W]
    mov ecx, [r15 + VKFB_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rbx + VKD_ST3D_FBVA]
    mov rcx, rax
    mov r8d, 1
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .err
    jmp .nx
.c_res:
    cmp eax, VK_OP_RESOLVE_IMG
    jne .c_blt
    mov rdi, rbx
    mov rsi, [r13 + VKR_PTR0]
    mov rdx, [r13 + VKR_PTR1]
    mov ecx, [r13 + VKR_U0]
    mov r8d, [r13 + VKR_U1]
    call PLT.vk_fermi_exec_resolve
    test eax, eax
    jnz .err
    jmp .nx
.c_blt:
    cmp eax, VK_OP_BLIT_IMG
    jne .c_cib
    mov rdi, rbx
    mov rsi, [r13 + VKR_PTR0]
    mov rdx, [r13 + VKR_PTR1]
    mov ecx, [r13 + VKR_U0]
    mov r8d, [r13 + VKR_U1]
    call PLT.vk_fermi_exec_blit
    test eax, eax
    jnz .err
    jmp .nx
.c_cib:
    cmp eax, VK_OP_COPY_IMG_BUF
    jne .c_cb
    mov r15, [r13 + VKR_PTR0]   ; im
    test r15, r15
    jz .cib_va
    cmp dword [r15 + VKIM_BL_DIRTY], 0
    je .cib_va
    mov rsi, [r15 + VKIM_BL_VA]
    test rsi, rsi
    jz .cib_va
    mov rdx, [r15 + VKIM_VA]
    test rdx, rdx
    jz .cib_va
    mov eax, [r15 + VKIM_TILE]
    mov [rsp + 0], rax
    mov rdi, [rbx + VKD_GPU]
    mov ecx, [r15 + VKIM_W]
    mov r8d, [r15 + VKIM_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    mov dword [r15 + VKIM_BL_DIRTY], 0
.cib_va:
    mov rsi, [rbx + VKD_ST3D_FBVA]
    test r15, r15
    jz .cib_go
    mov rax, [r15 + VKIM_VA]
    test rax, rax
    cmovnz rsi, rax
.cib_go:
    mov eax, [r13 + VKR_U0]
    mov ecx, [r13 + VKR_U1]
    imul rax, rcx
    shl rax, 2
    mov rdi, [rbx + VKD_GPU]
    mov rdx, [r13 + VKR_PTR1]
    mov rcx, rax
    mov r8d, 1
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .err
    jmp .nx
.c_cb:
    cmp eax, VK_OP_COPY_BUF
    jne .c_cbi
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [r13 + VKR_PTR0]
    mov rdx, [r13 + VKR_PTR1]
    mov ecx, [r13 + VKR_U0]
    mov r8d, 1
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .err
    mov dword [rbx + VKD_GPU_DIRTY], 1
    jmp .nx
.c_cbi:
    cmp eax, VK_OP_COPY_BUF_IMG
    jne .nx
    mov rdi, rbx
    mov rsi, [r13 + VKR_PTR0]
    mov rdx, [r13 + VKR_PTR1]
    mov ecx, [r13 + VKR_U0]
    mov r8d, [r13 + VKR_U1]
    call PLT.vk_fermi_upload_buf_img
    test eax, eax
    jnz .err
.nx:
    inc r14d
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, -1
.ret:
    mov ebx, eax
    mov rdi, [rsp + EC_HEAP]
    call PLT.free
    mov eax, ebx
    add rsp, EC_FRAME_SZ
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_exec_cb

include 'vk_fermi_cmd_p8.inc'

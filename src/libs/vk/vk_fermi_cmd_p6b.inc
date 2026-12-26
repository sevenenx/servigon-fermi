; =============================================================================
; vk_fermi_cmd_p6b.inc - Command Buffer Executor (Part 2b: Host-Cached Indirect)
; =============================================================================
.c_dind:
    cmp eax, VK_OP_DRAW_IDX_IND
    jne .c_erp
    mov r15, [rsp + EC_PIPE]
    test r15, r15
    jz .nx
    cmp dword [r15 + VKP_HAS_CGFX], 0
    je .nx
    mov dword [rsp + EC_USE_ADV], 1
    xor rax, rax
    cmp dword [rbx + VKD_GPU_DIRTY], 0
    jne .st_hm
    mov rcx, [r13 + VKR_PTR1]   ; ibf
    test rcx, rcx
    jz .st_hm
    mov rdx, [rcx + VKB_MEM]
    test rdx, rdx
    jz .st_hm
    mov rax, [rdx + VKM_MAPPED]
    test rax, rax
    jz .st_hm
    add rax, [rcx + VKB_MEM_OFF]
    mov edx, [r13 + VKR_U2]
    add rax, rdx
.st_hm:
    mov [rsp + EC_HM], rax
    xor r15d, r15d              ; k = 0
.ind_lp:
    cmp r15d, [r13 + VKR_U0]
    jae .nx
    cmp dword [rsp + EC_NADV], 16
    jae .nx
    mov qword [rsp + EC_ICMD], 0
    mov qword [rsp + EC_ICMD + 8], 0
    mov dword [rsp + EC_ICMD + 16], 0
    mov rax, [rsp + EC_HM]
    test rax, rax
    jz .ind_gpu
    mov ecx, [r13 + VKR_U1]
    imul rcx, r15
    lea rsi, [rax + rcx]
    lea rdi, [rsp + EC_ICMD]
    mov ecx, 5
    rep movsd
    jmp .ind_fill
.ind_gpu:
    mov ecx, [r13 + VKR_U1]
    imul rcx, r15
    mov rsi, [r13 + VKR_PTR0]
    add rsi, rcx
    mov rdi, [rbx + VKD_GPU]
    lea rdx, [rsp + EC_ICMD]
    mov ecx, 20
    call PLT.fermi_read
    test eax, eax
    jnz .err
.ind_fill:
    mov eax, [rsp + EC_NADV]
    imul rdx, rax, 192
    mov rdi, [rsp + EC_HEAP]
    lea rdi, [rdi + EH_CUST_CB + rdx]
    lea rsi, [rsp + EC_PCONST]
    mov ecx, 24
    rep movsq
    mov ecx, [rsp + EC_VB_SZ]
    mov [rsp + 0], rcx
    mov rcx, [rsp + EC_IB_VA]
    mov [rsp + 8], rcx
    mov ecx, [rsp + EC_IB_SZ]
    mov [rsp + 16], rcx
    mov ecx, [rsp + EC_ICMD + 0] ; indexCount
    mov [rsp + 24], rcx
    mov ecx, [rsp + EC_ICMD + 8] ; firstIndex
    mov [rsp + 32], rcx
    mov ecx, [rsp + EC_ICMD + 4] ; instanceCount
    mov [rsp + 40], rcx
    mov qword [rsp + 48], 0
    mov qword [rsp + 56], 0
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
    mov rdx, [rsp + EC_PIPE]
    mov rcx, [rsp + EC_DS]
    mov r9, [rsp + EC_VB_VA]
    call PLT.vk_fermi_fill_adv_draw
    inc dword [rsp + EC_NADV]
    inc r15d
    jmp .ind_lp

include 'vk_fermi_cmd_p7.inc'

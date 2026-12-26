; =============================================================================
; vk_fermi_dxvk_p5.inc - BindImageMemory2, ExtMemFd, FenceStatus & DXVK Lookup
; =============================================================================

plfunc vk_bind_im2
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi
    mov r13d, esi
    mov r14, rdx
    xor ebx, ebx
.lp:
    cmp ebx, r13d
    jae .ok
    imul rax, rbx, 0x28
    mov rdi, r12
    mov rsi, [r14 + rax + 0x10] ; image
    mov rdx, [r14 + rax + 0x18] ; mem
    mov rcx, [r14 + rax + 0x20] ; off
    call PLT.vk_fermi_BindImg
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_bind_im2

plfunc vk_get_mem_fd
    push rbx
    sub rsp, 8
    test rsi, rsi
    jz .einit
    mov rax, [rsi + 0x10]       ; i->mem
    test rax, rax
    jz .einit
    test rdx, rdx
    jz .einit
    mov rbx, rdx                ; fd_out
    cmp dword [rax + VKM_IS_GTT], 0
    je .nofd
    mov edi, [rax + VKM_GTT + GTT_FD]
    test edi, edi
    js .nofd
    call PLT.dup
    jmp .st
.nofd:
    mov eax, -1
.st:
    mov [rbx], eax
    test eax, eax
    js .efeat
    xor eax, eax
    jmp .ret
.efeat:
    mov eax, VK_ERROR_FEATURE_NOT_PRESENT
    jmp .ret
.einit:
    mov eax, VK_ERROR_INITIALIZATION_FAILED
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_get_mem_fd

plfunc vk_get_fence_st
    mov eax, VK_NOT_READY
    test rsi, rsi
    jz .ret
    cmp dword [rsi + VKF_SIG], 0
    je .ret
    xor eax, eax
.ret:
    pret
pendfunc vk_get_fence_st

plfunc vk_cmd_push_ds
    pret
pendfunc vk_cmd_push_ds

pfunc vk_fermi_lookup_dxvk_dev
    push rbx
    push r12
    mov rbx, rdi
    lea r12, [g_dxvk_tbl]
.lp:
    mov rsi, [r12]
    test rsi, rsi
    jz .null
    mov rdi, rbx
    call PLT.strcmp
    test eax, eax
    jz .hit
    add r12, 16
    jmp .lp
.hit:
    mov rax, [r12 + 8]
    jmp .ret
.null:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_lookup_dxvk_dev

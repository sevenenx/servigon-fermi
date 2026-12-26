; =============================================================================
; vk_fermi_cmd_p2.inc - Command Buffer Allocation & Recording Functions (Part 1)
; =============================================================================
section '.text' executable align 16

plfunc vk_rec_cmd
    mov eax, [rdi + VKCB_NCMDS]
    cmp eax, VK_MAX_CMDS
    jae .full
    lea ecx, [rax + 1]
    mov [rdi + VKCB_NCMDS], ecx
    imul rdx, rax, SZ_VKR
    lea rax, [rdi + VKCB_CMDS + rdx]
    mov r8, rax
    mov rdi, rax
    xor eax, eax
    mov ecx, SZ_VKR / 8
    rep stosq
    mov [r8 + VKR_OP], esi
    mov rax, r8
    pret
.full:
    xor eax, eax
    pret
pendfunc vk_rec_cmd

plfunc vk_alloc_cb
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi                ; d
    mov r13d, [rsi + 0x1C]      ; ai->commandBufferCount
    mov r14, rdx                ; out
    xor ebx, ebx
.lp:
    cmp ebx, r13d
    jae .ok
    mov edi, 1
    mov esi, SZ_VK_CB
    call PLT.calloc
    test rax, rax
    jz .oom
    mov qword [rax + VKCB_MAGIC], VK_ICD_LOADER_MAGIC
    mov [rax + VKCB_DEV], r12
    mov [r14 + rbx*8], rax
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_alloc_cb

plfunc vk_free_cb
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12d, edx               ; n
    mov r13, rcx                ; cbs
    xor ebx, ebx
.lp:
    cmp ebx, r12d
    jae .done
    mov rdi, [r13 + rbx*8]
    call PLT.free
    inc ebx
    jmp .lp
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_free_cb

plfunc vk_begin_cb
    mov dword [rdi + VKCB_NCMDS], 0
    xor eax, eax
    pret
pendfunc vk_begin_cb

plfunc vk_end_cb
    xor eax, eax
    pret
pendfunc vk_end_cb

plfunc vk_cmd_bind_pipe
    push rbx
    push r12
    mov ebx, esi
    mov r12, rdx
    mov esi, VK_OP_BIND_PIPE
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_U0], ebx
    mov [rax + VKR_PTR0], r12
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_bind_pipe

plfunc vk_cmd_bind_ds
    push rbx
    push r12
    mov ebx, r8d                ; n
    mov r12, r9                 ; ds
    mov esi, VK_OP_BIND_DS
    call vk_rec_cmd
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    mov rcx, [r12]
    mov [rax + VKR_PTR0], rcx
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_bind_ds

plfunc vk_cmd_push_const
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, ecx                ; off
    mov r12d, r8d               ; sz
    mov r13, r9                 ; val
    mov esi, VK_OP_PUSH_CONST
    call vk_rec_cmd
    test rax, rax
    jz .done
    lea ecx, [rbx + r12]
    cmp ecx, 192
    ja .done
    mov [rax + VKR_U0], ebx
    mov [rax + VKR_U1], r12d
    lea rdi, [rax + VKR_DATA]
    mov rsi, r13
    mov edx, r12d
    call PLT.memcpy
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_push_const

plfunc vk_cmd_dispatch
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, esi
    mov r12d, edx
    mov r13d, ecx
    mov esi, VK_OP_DISPATCH
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_U0], ebx
    mov [rax + VKR_U1], r12d
    mov [rax + VKR_U2], r13d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_dispatch

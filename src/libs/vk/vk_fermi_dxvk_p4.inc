; =============================================================================
; vk_fermi_dxvk_p4.inc - PipelineCache, MemReq2 & BindMem2
; =============================================================================

plfunc vk_create_pc
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VKPC
    call PLT.calloc
    test rax, rax
    jz .oom
    mov dword [rax + 0], 32
    mov dword [rax + 4], 1
    mov dword [rax + 8], 0x10DE
    mov dword [rax + 12], 0x0DEF
    mov rdx, [k_pc_uuid]
    mov [rax + 16], rdx
    mov rdx, [k_pc_uuid + 8]
    mov [rax + 24], rdx
    mov dword [rax + VKPC_ENT], 1
    test rbx, rbx
    jz .ok
    cmp qword [rbx + 0x18], 36  ; initialDataSize >= 36
    jb .ok
    mov rcx, [rbx + 0x20]       ; pInitialData
    test rcx, rcx
    jz .ok
    mov rdx, [rcx + 16]
    cmp rdx, [k_pc_uuid]
    jne .ok
    mov rdx, [rcx + 24]
    cmp rdx, [k_pc_uuid + 8]
    jne .ok
    mov edx, [rcx + 32]
    mov [rax + VKPC_ENT], edx
.ok:
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_create_pc

plfunc vk_get_pc_data
    push rbx
    push r12
    test rsi, rsi
    jz .ok
    test rdx, rdx
    jz .ok
    test rcx, rcx
    jnz .cp
    mov qword [rdx], SZ_VKPC
    jmp .ok
.cp:
    mov rbx, rdx                ; sz
    mov r12, [rbx]
    cmp r12, SZ_VKPC
    jbe .len_ok
    mov r12d, SZ_VKPC
.len_ok:
    mov rdi, rcx                ; data
    mov rdx, r12
    call PLT.memcpy
    mov [rbx], r12
    xor eax, eax
    mov ecx, VK_INCOMPLETE
    cmp r12, SZ_VKPC
    cmovb eax, ecx
    jmp .ret
.ok:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_get_pc_data

plfunc vk_merge_pc
    test rsi, rsi
    jz .ok
    test rcx, rcx
    jz .ok
    xor eax, eax
.lp:
    cmp eax, edx
    jae .ok
    mov r8, [rcx + rax*8]
    test r8, r8
    jz .nx
    mov r9d, [r8 + VKPC_ENT]
    add [rsi + VKPC_ENT], r9d
.nx:
    inc eax
    jmp .lp
.ok:
    xor eax, eax
    pret
pendfunc vk_merge_pc

plfunc vk_get_bmr2
    mov rsi, [rsi + 0x10]       ; i->buffer
    add rdx, 0x10               ; &o->req
    call PLT.vk_fermi_GetBufReq
    pret
pendfunc vk_get_bmr2

plfunc vk_get_imr2
    mov rsi, [rsi + 0x10]       ; i->image
    add rdx, 0x10               ; &o->req
    call PLT.vk_fermi_GetImgReq
    pret
pendfunc vk_get_imr2

plfunc vk_bind_bm2
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi                ; d
    mov r13d, esi               ; n
    mov r14, rdx                ; is
    xor ebx, ebx
.lp:
    cmp ebx, r13d
    jae .ok
    imul rax, rbx, 0x28         ; sizeof(vk_bbm2_t) = 40
    mov rdi, r12
    mov rsi, [r14 + rax + 0x10] ; buffer
    mov rdx, [r14 + rax + 0x18] ; mem
    mov rcx, [r14 + rax + 0x20] ; off
    call PLT.vk_fermi_BindBuf
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_bind_bm2

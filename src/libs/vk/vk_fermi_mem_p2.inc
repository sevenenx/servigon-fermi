; =============================================================================
; vk_fermi_mem_p2.inc - MapMem (Lazy Detile), UnmapMem & Buffers
; =============================================================================

pfunc vk_fermi_MapMem
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp+0]=arg7, [rsp+8]=pp
    mov r12, rdi                ; d
    mov rbx, rsi                ; m
    mov r13, rdx                ; off
    mov r14, rcx                ; sz
    mov [rsp + 8], r9           ; pp
    mov r15, [rbx + VKM_DIRTY_IMG]
    test r15, r15
    jz .chk_gtt
    cmp dword [r15 + VKIM_BL_DIRTY], 0
    je .chk_gtt
    mov eax, [r15 + VKIM_TILE]
    mov [rsp], rax
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [r15 + VKIM_BL_VA]
    mov rdx, [r15 + VKIM_VA]
    mov ecx, [r15 + VKIM_W]
    mov r8d, [r15 + VKIM_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    mov dword [r15 + VKIM_BL_DIRTY], 0
    mov qword [rbx + VKM_DIRTY_IMG], 0
.chk_gtt:
    cmp dword [rbx + VKM_IS_GTT], 0
    je .vram
    mov rax, [rbx + VKM_GTT + GTT_CPU]
    add rax, r13
    mov rcx, [rsp + 8]
    mov [rcx], rax
    xor eax, eax
    jmp .ret
.vram:
    cmp r14, -1
    je .rem
    mov rax, r13
    add rax, r14
    jc .rem
    cmp rax, [rbx + VKM_SIZE]
    ja .rem
    mov r15, r14
    jmp .chk_map
.rem:
    mov r15, [rbx + VKM_SIZE]
    sub r15, r13
.chk_map:
    cmp qword [rbx + VKM_MAPPED], 0
    jne .rd
    mov edi, 1
    mov rsi, [rbx + VKM_SIZE]
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [rbx + VKM_MAPPED], rax
.rd:
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rbx + VKM_VA]
    add rsi, r13
    mov rdx, [rbx + VKM_MAPPED]
    add rdx, r13
    mov rcx, r15
    call PLT.fermi_read
    test eax, eax
    jnz .lost
    mov rax, [rbx + VKM_MAPPED]
    add rax, r13
    mov rcx, [rsp + 8]
    mov [rcx], rax
    xor eax, eax
    jmp .ret
.lost:
    mov eax, VK_ERROR_DEVICE_LOST
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_MapMem

pfunc vk_fermi_UnmapMem
    test rsi, rsi
    jz .done
    cmp dword [rsi + VKM_IS_GTT], 0
    jne .done
    mov rdx, [rsi + VKM_MAPPED]
    test rdx, rdx
    jz .done
    mov rdi, [rdi + VKD_GPU]
    mov rcx, [rsi + VKM_SIZE]
    mov rsi, [rsi + VKM_VA]
    call PLT.fermi_write
.done:
    pret
pendfunc vk_fermi_UnmapMem

pfunc vk_fermi_CreateBuf
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_BUF
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rdx, [rbx + 0x18]       ; ci->size
    mov [rax + VKB_SIZE], rdx
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateBuf

pfunc vk_fermi_DestroyBuf
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_fermi_DestroyBuf

pfunc vk_fermi_GetBufReq
    mov rax, [rsi + VKB_SIZE]
    add rax, 255
    and rax, -256
    mov [rdx + 0], rax
    mov qword [rdx + 8], 256
    mov dword [rdx + 16], 3
    pret
pendfunc vk_fermi_GetBufReq

pfunc vk_fermi_BindBuf
    mov [rsi + VKB_MEM], rdx
    mov [rsi + VKB_MEM_OFF], rcx
    mov rax, [rdx + VKM_VA]
    add rax, rcx
    mov [rsi + VKB_VA], rax
    xor eax, eax
    pret
pendfunc vk_fermi_BindBuf

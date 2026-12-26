; =============================================================================
; vk_fermi_wsi_p6.inc - QueuePresent (Part 2: Xlib XShm) & WSI Lookup Tables
; =============================================================================
.chk_x11:
    cmp dword [rbx + VKSC_PLAT], VK_ICD_WSI_PLATFORM_XLIB
    jne .res
    cmp dword [rbx + VKSC_X_USESHM], 0
    je .res
    cmp qword [rbx + VKSC_DPY], 0
    je .res
    mov rax, [rbx + VKSC_X_IMG]
    mov r8, [rax + 0x10]        ; x_img->data
    test r15d, r15d
    jz .x_lin
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    mov rdx, [r14 + VKIM_BL_VA]
    mov ecx, [r14 + VKIM_TILE]
    call PLT.fermi_prime_present_tiled_xrgb
    jmp .x_put
.x_lin:
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    mov rdx, [r14 + VKIM_VA]
    mov rcx, r8
    call PLT.fermi_prime_present_xrgb
.x_put:
    mov qword [rsp + 0], 0
    mov qword [rsp + 8], 0
    mov eax, [rbx + VKSC_W]
    mov [rsp + 16], rax
    mov eax, [rbx + VKSC_H]
    mov [rsp + 24], rax
    mov qword [rsp + 32], 0
    mov rdi, [rbx + VKSC_DPY]
    mov rsi, [rbx + VKSC_HDL]
    mov rdx, [rbx + VKSC_X_GC]
    mov rcx, [rbx + VKSC_X_IMG]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.XShmPutImage
    mov rdi, [rbx + VKSC_DPY]
    call PLT.XFlush
.res:
    mov rax, [r13 + 0x38]       ; pResults
    test rax, rax
    jz .nx
    mov ecx, [rsp + 64]
    mov dword [rax + rcx*4], 0
.nx:
    inc dword [rsp + 64]
    jmp .lp
.ok:
    xor eax, eax
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_queue_present

plfunc vk_wsi_scan
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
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
pendfunc vk_wsi_scan

pfunc vk_fermi_lookup_wsi_inst
    lea rsi, [g_wsi_inst_tbl]
    call vk_wsi_scan
    pret
pendfunc vk_fermi_lookup_wsi_inst

pfunc vk_fermi_lookup_wsi_dev
    lea rsi, [g_wsi_dev_tbl]
    call vk_wsi_scan
    pret
pendfunc vk_fermi_lookup_wsi_dev

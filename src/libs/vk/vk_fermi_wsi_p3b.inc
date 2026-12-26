; =============================================================================
; vk_fermi_wsi_p3b.inc - Swapchain Create (Part 2: Xlib XShm & Epilog)
; =============================================================================
.chk_x11:
    cmp dword [rbx + VKSC_PLAT], VK_ICD_WSI_PLATFORM_XLIB
    jne .ok
    mov r14, [rbx + VKSC_DPY]
    test r14, r14
    jz .ok
    mov rsi, [rbx + VKSC_HDL]
    test rsi, rsi
    jz .ok
    mov rdi, r14
    xor edx, edx
    xor ecx, ecx
    call PLT.XCreateGC
    mov [rbx + VKSC_X_GC], rax
    mov rdi, r14
    call PLT.XShmQueryExtension
    test eax, eax
    jz .ok
    movsxd rax, dword [r14 + 0xE0] ; DefaultScreen(xd)
    shl rax, 7                  ; * sizeof(Screen) (0x80)
    add rax, [r14 + 0xE8]       ; screens + scr*0x80
    mov edx, [rax + 0x38]       ; root_depth
    mov rsi, [rax + 0x40]       ; root_visual
    mov ecx, [rbx + VKSC_W]
    mov [rsp + 0], rcx
    mov ecx, [rbx + VKSC_H]
    mov [rsp + 8], rcx
    mov rdi, r14
    mov ecx, 2                  ; ZPixmap
    xor r8d, r8d
    lea r9, [rbx + VKSC_X_SHM]
    call PLT.XShmCreateImage
    mov [rbx + VKSC_X_IMG], rax
    test rax, rax
    jz .ok
    xor edi, edi                ; IPC_PRIVATE
    mov rsi, [rsp + 64]         ; fsz
    mov edx, 0x3B6              ; IPC_CREAT | 0666
    call PLT.shmget
    mov [rbx + VKSC_X_SHM + 8], eax
    test eax, eax
    js .ok
    mov edi, eax
    xor esi, esi
    xor edx, edx
    call PLT.shmat
    mov [rbx + VKSC_X_SHM + 16], rax
    mov rcx, [rbx + VKSC_X_IMG]
    mov [rcx + 0x10], rax       ; x_img->data
    mov dword [rbx + VKSC_X_SHM + 24], 0
    lea rdi, [vk_xshm_eh]
    call PLT.XSetErrorHandler
    mov [rsp + 80], rax         ; old_eh
    mov dword [g_vk_xshm_err], 0
    mov rdi, r14
    lea rsi, [rbx + VKSC_X_SHM]
    call PLT.XShmAttach
    test eax, eax
    jz .x_res_eh
    mov rdi, r14
    xor esi, esi
    call PLT.XSync
    cmp dword [g_vk_xshm_err], 0
    jne .x_res_eh
    mov dword [rbx + VKSC_X_USESHM], 1
.x_res_eh:
    mov rdi, [rsp + 80]
    call PLT.XSetErrorHandler
    mov edi, [rbx + VKSC_X_SHM + 8]
    xor esi, esi                ; IPC_RMID
    xor edx, edx
    call PLT.shmctl
    cmp dword [rbx + VKSC_X_USESHM], 0
    jne .ok
    mov rdi, [rbx + VKSC_X_SHM + 16]
    call PLT.shmdt
    mov rdi, [rbx + VKSC_X_IMG]
    mov qword [rdi + 0x10], 0
    call qword [rdi + 0x60]     ; XDestroyImage
    mov qword [rbx + VKSC_X_IMG], 0
.ok:
    mov rax, [rsp + 72]
    mov [rax], rbx
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_create_sc

; =============================================================================
; vk_fermi_wsi_p2.inc - Wayland Shm Listener, Surface & Caps/Formats/Modes
; =============================================================================
section '.text' executable align 16

plfunc vk_shm_global
    push rbx
    push r12
    push r13
    sub rsp, 40                 ; [0..23]=args 7,8,9
    mov rbx, rdi                ; d (sc)
    mov r12, rsi                ; r (registry)
    mov r13d, edx               ; n (name)
    mov rax, [GOT.wl_shm_interface]
    mov rdi, rcx                ; iface
    mov rsi, [rax]              ; wl_shm_interface.name
    call PLT.strcmp
    test eax, eax
    jnz .done
    mov rdx, [GOT.wl_shm_interface]
    mov rax, [rdx]
    mov [rsp + 0], rax          ; interface->name
    mov qword [rsp + 8], 1      ; version
    mov qword [rsp + 16], 0     ; NULL
    mov rdi, r12
    xor esi, esi                ; WL_REGISTRY_BIND = 0
    mov ecx, 1                  ; version
    xor r8d, r8d                ; flags
    mov r9d, r13d               ; name
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov [rbx + VKSC_WL_SHM], rax
.done:
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_shm_global

plfunc vk_shm_rem
    pret
pendfunc vk_shm_rem

plfunc vk_xshm_eh
    mov dword [g_vk_xshm_err], 1
    xor eax, eax
    pret
pendfunc vk_xshm_eh

plfunc vk_create_surf
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi                ; plat
    mov r12, rsi                ; ci
    mov r13, rdx                ; out
    mov edi, 1
    mov esi, 24                 ; sizeof(VkSurfaceKHR_T)
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [rax + 0], ebx
    mov rcx, [r12 + 0x18]       ; ci->display
    mov [rax + 8], rcx
    mov rcx, [r12 + 0x20]       ; ci->handle
    mov [rax + 16], rcx
    mov [r13], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_create_surf

plfunc vk_create_wl_surf
    mov edi, VK_ICD_WSI_PLATFORM_WAYLAND
    mov rdx, rcx
    call vk_create_surf
    pret
pendfunc vk_create_wl_surf

plfunc vk_create_xlib_surf
    mov edi, VK_ICD_WSI_PLATFORM_XLIB
    mov rdx, rcx
    call vk_create_surf
    pret
pendfunc vk_create_xlib_surf

plfunc vk_create_xcb_surf
    mov edi, VK_ICD_WSI_PLATFORM_XCB
    mov rdx, rcx
    call vk_create_surf
    pret
pendfunc vk_create_xcb_surf

plfunc vk_destroy_surf
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_destroy_surf

plfunc vk_surf_support
    test rcx, rcx
    jz .ok
    mov dword [rcx], 1
.ok:
    xor eax, eax
    pret
pendfunc vk_surf_support

plfunc vk_wl_pres_sup
    mov eax, 1
    pret
pendfunc vk_wl_pres_sup

plfunc vk_xlib_pres_sup
    mov eax, 1
    pret
pendfunc vk_xlib_pres_sup

plfunc vk_surf_caps
    mov dword [rdx + 0x00], 2
    mov dword [rdx + 0x04], 2
    mov dword [rdx + 0x08], -1
    mov dword [rdx + 0x0C], -1
    mov dword [rdx + 0x10], 1
    mov dword [rdx + 0x14], 1
    mov dword [rdx + 0x18], 4096
    mov dword [rdx + 0x1C], 4096
    mov dword [rdx + 0x20], 1
    mov dword [rdx + 0x24], 1
    mov dword [rdx + 0x28], 1
    mov dword [rdx + 0x2C], 1
    mov dword [rdx + 0x30], 0x1F
    xor eax, eax
    pret
pendfunc vk_surf_caps

plfunc vk_surf_formats
    test rcx, rcx
    jnz .fill
    mov dword [rdx], 2
    xor eax, eax
    pret
.fill:
    mov eax, [rdx]
    cmp eax, 1
    jb .done
    mov dword [rcx + 0], 37
    mov dword [rcx + 4], 0
    cmp eax, 2
    jb .done
    mov dword [rcx + 8], 44
    mov dword [rcx + 12], 0
    mov dword [rdx], 2
.done:
    xor eax, eax
    pret
pendfunc vk_surf_formats

plfunc vk_surf_modes
    test rcx, rcx
    jnz .fill
    mov dword [rdx], 2
    xor eax, eax
    pret
.fill:
    mov eax, [rdx]
    cmp eax, 1
    jb .done
    mov dword [rcx + 0], 2
    cmp eax, 2
    jb .done
    mov dword [rcx + 4], 0
    mov dword [rdx], 2
.done:
    xor eax, eax
    pret
pendfunc vk_surf_modes

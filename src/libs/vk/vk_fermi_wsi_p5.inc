; =============================================================================
; vk_fermi_wsi_p5.inc - QueuePresent (Part 1: Lazy Detile & Wayland Present)
; =============================================================================

plfunc vk_queue_present
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [0..39]=args, [48]=idx, [52]=tiled, [56]=im, [64]=i
    mov r12, [rdi + VKQ_DEV]    ; dev
    mov r13, rsi                ; pi
    mov dword [rsp + 64], 0     ; i = 0
.lp:
    mov eax, [rsp + 64]
    cmp eax, [r13 + 0x20]       ; swapchainCount
    jae .ok
    mov rcx, [r13 + 0x28]       ; pSwapchains
    mov rbx, [rcx + rax*8]      ; sc
    mov rcx, [r13 + 0x30]       ; pImageIndices
    mov edx, [rcx + rax*4]
    and edx, 1
    mov [rsp + 48], edx         ; idx
    mov r14, [rbx + VKSC_IMGS + rdx*8] ; im
    mov [rsp + 56], r14
    xor r15d, r15d              ; tiled = 0
    cmp dword [r14 + VKIM_BL_DIRTY], 0
    je .chk_plat
    cmp qword [r14 + VKIM_BL_VA], 0
    je .det
    cmp dword [rbx + VKSC_PRIME + FPM_TURBO], 0
    je .det
    mov r15d, 1
    jmp .chk_plat
.det:
    mov eax, [r14 + VKIM_TILE]
    mov [rsp + 0], rax
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [r14 + VKIM_BL_VA]
    mov rdx, [r14 + VKIM_VA]
    mov ecx, [rbx + VKSC_W]
    mov r8d, [rbx + VKSC_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    mov dword [r14 + VKIM_BL_DIRTY], 0
.chk_plat:
    mov [rsp + 52], r15d
    cmp dword [rbx + VKSC_PLAT], VK_ICD_WSI_PLATFORM_WAYLAND
    jne .chk_x11
    mov edx, [rsp + 48]
    cmp qword [rbx + VKSC_WL_BUFS + rdx*8], 0
    je .res
    cmp qword [rbx + VKSC_HDL], 0
    je .res
    mov r8, [rbx + VKSC_WL_PX + rdx*8]
    test r15d, r15d
    jz .wl_lin
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    mov rdx, [r14 + VKIM_BL_VA]
    mov ecx, [r14 + VKIM_TILE]
    call PLT.fermi_prime_present_tiled_xrgb
    jmp .wl_att
.wl_lin:
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    mov rdx, [r14 + VKIM_VA]
    mov rcx, r8
    call PLT.fermi_prime_present_xrgb
.wl_att:
    mov r15, [rbx + VKSC_HDL]   ; ws
    mov rdi, r15
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov edx, [rsp + 48]
    mov qword [rsp + 0], 0
    mov qword [rsp + 8], 0
    mov rdi, r15
    mov esi, 1                  ; WL_SURFACE_ATTACH
    mov r9, [rbx + VKSC_WL_BUFS + rdx*8]
    xor edx, edx
    xor r8d, r8d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov rdi, r15
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov qword [rsp + 0], 0
    mov eax, [rbx + VKSC_W]
    mov [rsp + 8], rax
    mov eax, [rbx + VKSC_H]
    mov [rsp + 16], rax
    mov rdi, r15
    mov esi, 9                  ; WL_SURFACE_DAMAGE_BUFFER
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov rdi, r15
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov rdi, r15
    mov esi, 6                  ; WL_SURFACE_COMMIT
    xor edx, edx
    xor r8d, r8d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov rdi, [rbx + VKSC_DPY]
    call PLT.wl_display_flush
    jmp .res

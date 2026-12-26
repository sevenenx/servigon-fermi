; =============================================================================
; vk_fermi_wsi_p3.inc - Swapchain Create (Part 1: Images & Wayland wl_shm)
; =============================================================================

plfunc vk_create_sc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88                 ; [0..39]=args, [48..63]=ls, [64]=fsz, [72]=out, [80]=scratch
    mov r12, rdi                ; d
    mov r13, rsi                ; ci
    mov [rsp + 72], rcx         ; out
    mov edi, 1
    mov esi, SZ_VKSC
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rbx, rax                ; sc
    mov [rbx + VKSC_DEV], r12
    mov rax, [r13 + 0x18]       ; ci->surface
    test rax, rax
    jz .no_s
    mov ecx, [rax + 0]
    mov [rbx + VKSC_PLAT], ecx
    mov rcx, [rax + 8]
    mov [rbx + VKSC_DPY], rcx
    mov rcx, [rax + 16]
    mov [rbx + VKSC_HDL], rcx
.no_s:
    mov eax, [r13 + 0x2C]       ; ci->imageExtent.width
    mov [rbx + VKSC_W], eax
    mov ecx, [r13 + 0x30]       ; ci->imageExtent.height
    mov [rbx + VKSC_H], ecx
    imul rax, rcx
    shl rax, 2
    mov [rsp + 64], rax         ; fsz
    lea rax, [r12 + VKD_SDIR]
    mov [rsp + 0], rax
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    mov edx, [rbx + VKSC_W]
    mov ecx, edx
    mov r8d, [rbx + VKSC_H]
    xor r9d, r9d
    call PLT.fermi_prime_init
    xor r14d, r14d              ; i = 0
.im_lp:
    mov edi, 1
    mov esi, SZ_VK_IMG
    call PLT.calloc
    mov r15, rax
    mov [rbx + VKSC_IMGS + r14*8], r15
    mov eax, [rbx + VKSC_W]
    mov [r15 + VKIM_W], eax
    mov eax, [rbx + VKSC_H]
    mov [r15 + VKIM_H], eax
    mov eax, [r13 + 0x24]       ; ci->imageFormat
    mov [r15 + VKIM_FMT], eax
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rsp + 64]
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r15 + VKIM_VA], rax
    inc r14d
    cmp r14d, 2
    jb .im_lp
    cmp dword [rbx + VKSC_PLAT], VK_ICD_WSI_PLATFORM_WAYLAND
    jne .chk_x11
    mov r14, [rbx + VKSC_DPY]
    test r14, r14
    jz .ok
    mov rdi, r14
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov rdi, r14
    mov esi, 1                  ; WL_DISPLAY_GET_REGISTRY
    mov rdx, [GOT.wl_registry_interface]
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov r15, rax                ; reg
    lea rax, [vk_shm_global]
    mov [rsp + 48], rax
    lea rax, [vk_shm_rem]
    mov [rsp + 56], rax
    mov rdi, r15
    lea rsi, [rsp + 48]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
    mov rdi, r14
    call PLT.wl_display_roundtrip
    mov rdi, r15
    call PLT.wl_proxy_destroy
    cmp qword [rbx + VKSC_WL_SHM], 0
    je .ok
    mov rax, [rsp + 64]
    shl rax, 1
    mov [rbx + VKSC_WL_SZ], rax
    lea rdi, [k_memfd_nm]
    mov esi, 1                  ; MFD_CLOEXEC
    call PLT.memfd_create
    mov r14d, eax               ; fd
    test r14d, r14d
    js .ok
    mov edi, r14d
    mov rsi, [rbx + VKSC_WL_SZ]
    call PLT.ftruncate
    test eax, eax
    jnz .cl_fd
    xor edi, edi
    mov rsi, [rbx + VKSC_WL_SZ]
    mov edx, 3                  ; PROT_READ | PROT_WRITE
    mov ecx, 1                  ; MAP_SHARED
    mov r8d, r14d
    xor r9d, r9d
    call PLT.mmap
    mov [rbx + VKSC_WL_MEM], rax
    mov rdi, [rbx + VKSC_WL_SHM]
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov [rsp + 0], r14          ; fd
    mov rax, [rbx + VKSC_WL_SZ]
    mov [rsp + 8], rax          ; (int32_t)wl_sz
    mov rdi, [rbx + VKSC_WL_SHM]
    xor esi, esi                ; WL_SHM_CREATE_POOL
    mov rdx, [GOT.wl_shm_pool_interface]
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov r15, rax                ; pool
    xor r13d, r13d              ; i = 0
.wl_lp:
    mov rax, [rsp + 64]
    imul rax, r13               ; off = i * fsz
    mov rcx, [rbx + VKSC_WL_MEM]
    add rcx, rax
    mov [rbx + VKSC_WL_PX + r13*8], rcx
    mov [rsp + 80], rax
    mov rdi, r15
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov rax, [rsp + 80]
    mov [rsp + 0], rax          ; offset
    mov eax, [rbx + VKSC_W]
    mov [rsp + 8], rax          ; w
    mov edx, [rbx + VKSC_H]
    mov [rsp + 16], rdx         ; h
    shl eax, 2
    mov [rsp + 24], rax         ; stride
    mov qword [rsp + 32], 1     ; WL_SHM_FORMAT_XRGB8888
    mov rdi, r15
    xor esi, esi                ; WL_SHM_POOL_CREATE_BUFFER
    mov rdx, [GOT.wl_buffer_interface]
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov [rbx + VKSC_WL_BUFS + r13*8], rax
    inc r13d
    cmp r13d, 2
    jb .wl_lp
    mov rdi, r15
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov rdi, r15
    mov esi, 1                  ; WL_SHM_POOL_DESTROY
    xor edx, edx
    mov r8d, 1                  ; WL_MARSHAL_FLAG_DESTROY
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
.cl_fd:
    mov edi, r14d
    call PLT.close
    jmp .ok

include 'vk_fermi_wsi_p3b.inc'

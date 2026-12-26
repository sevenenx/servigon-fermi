; =============================================================================
; vk_fermi_wsi_p4.inc - Swapchain Destroy, GetImages & AcquireNext
; =============================================================================

plfunc vk_destroy_sc
    push rbx
    push r12
    push r13
    sub rsp, 8
    test rsi, rsi
    jz .done
    mov r12, rdi                ; d
    mov rbx, rsi                ; sc
    xor r13d, r13d              ; i = 0
.lp:
    mov rdi, [rbx + VKSC_WL_BUFS + r13*8]
    test rdi, rdi
    jz .im
    call PLT.wl_proxy_get_version
    mov ecx, eax
    mov rdi, [rbx + VKSC_WL_BUFS + r13*8]
    xor esi, esi                ; WL_BUFFER_DESTROY
    xor edx, edx
    mov r8d, 1                  ; WL_MARSHAL_FLAG_DESTROY
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
.im:
    mov rax, [rbx + VKSC_IMGS + r13*8]
    test rax, rax
    jz .nx
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rax + VKIM_VA]
    call PLT.fermi_free
    mov rdi, [rbx + VKSC_IMGS + r13*8]
    call PLT.free
.nx:
    inc r13d
    cmp r13d, 2
    jb .lp
    mov rdi, [rbx + VKSC_WL_MEM]
    test rdi, rdi
    jz .shm
    mov rsi, [rbx + VKSC_WL_SZ]
    call PLT.munmap
.shm:
    mov rdi, [rbx + VKSC_WL_SHM]
    test rdi, rdi
    jz .xshm
    call PLT.wl_proxy_destroy
.xshm:
    cmp dword [rbx + VKSC_X_USESHM], 0
    je .xgc
    mov rdi, [rbx + VKSC_DPY]
    test rdi, rdi
    jz .xgc
    lea rsi, [rbx + VKSC_X_SHM]
    call PLT.XShmDetach
    mov rdi, [rbx + VKSC_X_IMG]
    mov qword [rdi + 0x10], 0
    call qword [rdi + 0x60]     ; XDestroyImage
    mov rdi, [rbx + VKSC_X_SHM + 16]
    call PLT.shmdt
.xgc:
    mov rsi, [rbx + VKSC_X_GC]
    test rsi, rsi
    jz .pfini
    mov rdi, [rbx + VKSC_DPY]
    test rdi, rdi
    jz .pfini
    call PLT.XFreeGC
.pfini:
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKSC_PRIME]
    call PLT.fermi_prime_fini
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_destroy_sc

plfunc vk_get_sc_imgs
    test rcx, rcx
    jnz .cp
    mov dword [rdx], 2
    xor eax, eax
    pret
.cp:
    mov eax, [rdx]
    xor r8d, r8d
.lp:
    cmp r8d, eax
    jae .fin
    cmp r8d, 2
    jae .fin
    mov r9, [rsi + VKSC_IMGS + r8*8]
    mov [rcx + r8*8], r9
    inc r8d
    jmp .lp
.fin:
    mov [rdx], r8d
    xor eax, eax
    pret
pendfunc vk_get_sc_imgs

plfunc vk_acquire_next
    test r8, r8
    jz .idx
    mov dword [r8 + VKF_SIG], 1
.idx:
    mov eax, [rsi + VKSC_CUR]
    mov [r9], eax
    xor dword [rsi + VKSC_CUR], 1
    xor eax, eax
    pret
pendfunc vk_acquire_next

include 'vk_fermi_wsi_p5.inc'
include 'vk_fermi_wsi_p6.inc'

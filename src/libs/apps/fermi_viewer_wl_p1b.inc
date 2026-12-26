; fermi_viewer_wl_p1b.inc - wl_cb_reg_global

plfunc wl_cb_reg_global
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; w
    mov r12, rsi                ; reg
    mov r13d, edx               ; name
    mov r14, rcx                ; iface
    mov rax, [GOT.wl_compositor_interface]
    mov rdi, r14
    mov rsi, [rax]
    call PLT.strcmp
    test eax, eax
    jnz .chk_shm
    mov rdi, r12
    mov esi, r13d
    mov rdx, [GOT.wl_compositor_interface]
    mov ecx, 4
    call wl_bind
    mov [rbx + WL_COMP], rax
    jmp .done
.chk_shm:
    mov rax, [GOT.wl_shm_interface]
    mov rdi, r14
    mov rsi, [rax]
    call PLT.strcmp
    test eax, eax
    jnz .chk_wmb
    mov rdi, r12
    mov esi, r13d
    mov rdx, [GOT.wl_shm_interface]
    mov ecx, 1
    call wl_bind
    mov [rbx + WL_SHM], rax
    jmp .done
.chk_wmb:
    lea rax, [xdg_wm_base_interface]
    mov rdi, r14
    mov rsi, [rax]
    call PLT.strcmp
    test eax, eax
    jnz .done
    mov rdi, r12
    mov esi, r13d
    lea rdx, [xdg_wm_base_interface]
    mov ecx, 1
    call wl_bind
    mov [rbx + WL_WM_BASE], rax
    mov rdi, rax
    lea rsi, [wl_wm_ls]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc wl_cb_reg_global

include 'fermi_viewer_wl_p2.inc'

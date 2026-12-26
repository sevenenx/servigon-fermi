; fermi_viewer_wl_p4.inc - fv_wl_poll_closed & fv_wl_close

pfunc fv_wl_poll_closed
    push rbx
    sub rsp, 8
    mov eax, 1
    test rdi, rdi
    jz .ret
    mov rbx, rdi
    mov rdi, [rbx + WL_DPY]
    call PLT.wl_display_dispatch_pending
    mov eax, [rbx + WL_CLOSED]
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc fv_wl_poll_closed

pfunc fv_wl_close
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov rbx, rdi
    mov rdi, [rbx + WL_TOPLEVEL]
    test rdi, rdi
    jz .c_xs
    mov esi, XDG_TOPLEVEL_DESTROY
    call wl_destroy_op
.c_xs:
    mov rdi, [rbx + WL_XDG_SURF]
    test rdi, rdi
    jz .c_surf
    mov esi, XDG_SURFACE_DESTROY
    call wl_destroy_op
.c_surf:
    mov rdi, [rbx + WL_SURF]
    test rdi, rdi
    jz .c_b0
    mov esi, WL_SURFACE_DESTROY
    call wl_destroy_op
.c_b0:
    mov rdi, [rbx + WL_BUF0]
    test rdi, rdi
    jz .c_b1
    mov esi, WL_BUFFER_DESTROY
    call wl_destroy_op
.c_b1:
    mov rdi, [rbx + WL_BUF1]
    test rdi, rdi
    jz .c_mem
    mov esi, WL_BUFFER_DESTROY
    call wl_destroy_op
.c_mem:
    mov rdi, [rbx + WL_POOL_MEM]
    test rdi, rdi
    jz .c_wmb
    mov rsi, [rbx + WL_POOL_SZ]
    call PLT.munmap
.c_wmb:
    mov rdi, [rbx + WL_WM_BASE]
    test rdi, rdi
    jz .c_shm
    mov esi, XDG_WM_BASE_DESTROY
    call wl_destroy_op
.c_shm:
    mov rdi, [rbx + WL_SHM]
    test rdi, rdi
    jz .c_comp
    call PLT.wl_proxy_destroy
.c_comp:
    mov rdi, [rbx + WL_COMP]
    test rdi, rdi
    jz .c_reg
    call PLT.wl_proxy_destroy
.c_reg:
    mov rdi, [rbx + WL_REG]
    test rdi, rdi
    jz .c_dpy
    call PLT.wl_proxy_destroy
.c_dpy:
    mov rdi, [rbx + WL_DPY]
    test rdi, rdi
    jz .c_free
    call PLT.wl_display_flush
    mov rdi, [rbx + WL_DPY]
    call PLT.wl_display_disconnect
.c_free:
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc fv_wl_close

pic_noexec_stack

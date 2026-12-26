; fermi_viewer_wl_p3.inc - fv_wl_open tail + present/poll/close

    xor r15d, r15d              ; i = 0, 1
.buf_l:
    cmp r15d, 2
    jge .buf_done
    mov rax, [rsp + 16]         ; fsz
    imul rax, r15               ; off = i * fsz
    mov r14, rax                ; save off
    add rax, [rbx + WL_POOL_MEM]
    mov [rbx + WL_PX0 + r15*8], rax
    mov rdi, [rsp + 24]         ; pool
    call PLT.wl_proxy_get_version
    sub rsp, 48
    mov [rsp], r14              ; offset
    mov edx, [rsp + 48]         ; width
    mov [rsp + 8], rdx
    mov ecx, [rsp + 52]         ; height
    mov [rsp + 16], rcx
    shl edx, 2                  ; stride = width * 4
    mov [rsp + 24], rdx
    mov qword [rsp + 32], WL_SHM_FORMAT_XRGB8888
    mov rdi, [rsp + 48 + 24]    ; pool
    mov esi, WL_SHM_POOL_CREATE_BUFFER
    mov rdx, [GOT.wl_buffer_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 48
    mov [rbx + WL_BUF0 + r15*8], rax
    mov rdi, rax
    lea rsi, [wl_buf_ls]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
    inc r15d
    jmp .buf_l
.buf_done:
    mov rdi, [rsp + 24]
    mov esi, WL_SHM_POOL_DESTROY
    call wl_destroy_op
    ; Create wl_surface, xdg_surface, xdg_toplevel
    mov rdi, [rbx + WL_COMP]
    call PLT.wl_proxy_get_version
    mov rdi, [rbx + WL_COMP]
    mov esi, WL_COMPOSITOR_CREATE_SURF
    mov rdx, [GOT.wl_surface_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov [rbx + WL_SURF], rax
    mov rdi, [rbx + WL_WM_BASE]
    call PLT.wl_proxy_get_version
    sub rsp, 16
    mov rcx, [rbx + WL_SURF]
    mov [rsp], rcx
    mov rdi, [rbx + WL_WM_BASE]
    mov esi, XDG_WM_BASE_GET_XDG_SURF
    lea rdx, [xdg_surface_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 16
    mov [rbx + WL_XDG_SURF], rax
    mov rdi, rax
    lea rsi, [wl_xs_ls]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
    mov rdi, [rbx + WL_XDG_SURF]
    call PLT.wl_proxy_get_version
    mov rdi, [rbx + WL_XDG_SURF]
    mov esi, XDG_SURFACE_GET_TOPLEVEL
    lea rdx, [xdg_toplevel_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov [rbx + WL_TOPLEVEL], rax
    mov rdi, rax
    lea rsi, [wl_top_ls]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
    mov rdi, [rbx + WL_TOPLEVEL]
    mov esi, XDG_TOPLEVEL_SET_TITLE
    mov rdx, [rsp + 8]
    call wl_set_str
    mov rdi, [rbx + WL_TOPLEVEL]
    mov esi, XDG_TOPLEVEL_SET_APP_ID
    lea rdx, [k_app_id]
    call wl_set_str
    mov rdi, [rbx + WL_SURF]
    call PLT.wl_proxy_get_version
    mov rdi, [rbx + WL_SURF]
    mov esi, WL_SURFACE_COMMIT
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    xor r15d, r15d
.cfg_l:
    cmp r15d, 20
    jge .ret_w
    cmp dword [rbx + WL_CFG], 0
    jne .ret_w
    mov rdi, [rbx + WL_DPY]
    call PLT.wl_display_roundtrip
    inc r15d
    jmp .cfg_l
.ret_w:
    mov rax, rbx
    jmp .ret
.fail_close:
    mov rdi, rbx
    call fv_wl_close
.ret_null:
    xor eax, eax
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fv_wl_open

include 'fermi_viewer_wl_p3b.inc'

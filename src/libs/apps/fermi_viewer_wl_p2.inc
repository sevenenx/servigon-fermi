; fermi_viewer_wl_p2.inc - Remaining Wayland callbacks + fv_wl_open

plfunc wl_cb_reg_rem
    pret
pendfunc wl_cb_reg_rem

plfunc wl_cb_xs_cfg
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi                ; w
    mov r12, rsi                ; xs
    mov r13d, edx               ; serial
    mov rdi, r12
    call PLT.wl_proxy_get_version
    mov rdi, r12
    mov esi, XDG_SURFACE_ACK_CONFIGURE
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    mov r9d, r13d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov dword [rbx + WL_CFG], 1
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc wl_cb_xs_cfg

plfunc wl_cb_top_cfg
    pret
pendfunc wl_cb_top_cfg

plfunc wl_cb_top_close
    mov dword [rdi + WL_CLOSED], 1
    pret
pendfunc wl_cb_top_close

plfunc wl_cb_buf_rel
    cmp rsi, [rdi + WL_BUF0]
    jne .chk1
    mov dword [rdi + WL_BUSY0], 0
.chk1:
    cmp rsi, [rdi + WL_BUF1]
    jne .done
    mov dword [rdi + WL_BUSY1], 0
.done:
    pret
pendfunc wl_cb_buf_rel

; fv_win_t *fv_wl_open(uint32_t width, uint32_t height, const char *title)
; Locals (5 callee=40B, sub rsp, 40 -> 80B aligned):
;  [rsp+0]=width, [rsp+4]=height, [rsp+8]=title, [rsp+16]=fsz, [rsp+24]=pool
pfunc fv_wl_open
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40
    mov [rsp], edi
    mov [rsp + 4], esi
    mov [rsp + 8], rdx
    xor edi, edi
    call PLT.wl_display_connect
    test rax, rax
    jz .ret_null
    mov r12, rax                ; dpy
    mov edi, 1
    mov esi, SZ_WL_WIN
    call PLT.calloc
    test rax, rax
    jnz .got_w
    mov rdi, r12
    call PLT.wl_display_disconnect
    jmp .ret_null
.got_w:
    mov rbx, rax                ; w
    mov [rbx + WL_DPY], r12
    mov eax, [rsp]
    mov [rbx + WL_W], eax
    mov eax, [rsp + 4]
    mov [rbx + WL_H], eax
    ; w->reg = wl_display_get_registry(dpy)
    mov rdi, r12
    call PLT.wl_proxy_get_version
    mov rdi, r12
    mov esi, WL_DISPLAY_GET_REGISTRY
    mov rdx, [GOT.wl_registry_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov [rbx + WL_REG], rax
    mov rdi, rax
    lea rsi, [wl_reg_ls]
    mov rdx, rbx
    call PLT.wl_proxy_add_listener
    mov rdi, r12
    call PLT.wl_display_roundtrip
    cmp qword [rbx + WL_COMP], 0
    je .fail_close
    cmp qword [rbx + WL_SHM], 0
    je .fail_close
    cmp qword [rbx + WL_WM_BASE], 0
    je .fail_close
    ; Create memfd + mmap double-buffered pool
    mov eax, [rsp]
    mov ecx, [rsp + 4]
    imul rax, rcx
    shl rax, 2
    mov [rsp + 16], rax         ; fsz
    lea r13, [rax + rax]        ; pool_sz
    mov [rbx + WL_POOL_SZ], r13
    lea rdi, [k_memfd_name]
    mov esi, MFD_CLOEXEC
    call PLT.memfd_create
    mov r14d, eax               ; fd
    test r14d, r14d
    js .fail_close
    mov edi, r14d
    mov rsi, r13
    call PLT.ftruncate
    test eax, eax
    jz .trunc_ok
    mov edi, r14d
    call PLT.close
    jmp .fail_close
.trunc_ok:
    xor edi, edi
    mov rsi, r13
    mov edx, PROT_RW
    mov ecx, MAP_SHARED
    mov r8d, r14d
    xor r9d, r9d
    call PLT.mmap
    cmp rax, -1
    jne .mmap_ok
    mov edi, r14d
    call PLT.close
    jmp .fail_close
.mmap_ok:
    mov [rbx + WL_POOL_MEM], rax
    ; pool = wl_shm_create_pool(w->shm, fd, pool_sz)
    mov rdi, [rbx + WL_SHM]
    call PLT.wl_proxy_get_version
    sub rsp, 16
    mov [rsp], r14
    mov [rsp + 8], r13
    mov rdi, [rbx + WL_SHM]
    mov esi, WL_SHM_CREATE_POOL
    mov rdx, [GOT.wl_shm_pool_interface]
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 16
    mov [rsp + 24], rax         ; pool
    mov edi, r14d
    call PLT.close

include 'fermi_viewer_wl_p3.inc'

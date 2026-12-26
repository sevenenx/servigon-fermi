; fermi_viewer_wl_p3b.inc - fv_wl_present_xrgb

; void fv_wl_present_xrgb(w, xrgb, title)
pfunc fv_wl_present_xrgb
    push rbx
    push r12
    push r13
    push r14
    test rdi, rdi
    jz .done
    cmp dword [rdi + WL_CLOSED], 0
    jne .done
    mov rbx, rdi                ; w
    mov r12, rsi                ; xrgb
    mov r13, rdx                ; title
    mov rdi, [rbx + WL_DPY]
    call PLT.wl_display_dispatch_pending
    mov r14d, [rbx + WL_CUR]
    cmp dword [rbx + WL_BUSY0 + r14*4], 0
    je .idx_ok
    xor r14d, 1
.idx_ok:
    mov eax, r14d
    xor eax, 1
    mov [rbx + WL_CUR], eax
    mov eax, [rbx + WL_W]
    mov ecx, [rbx + WL_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, [rbx + WL_PX0 + r14*8]
    mov rsi, r12
    mov rdx, rax
    call PLT.memcpy
    test r13, r13
    jz .no_t
    mov rdi, [rbx + WL_TOPLEVEL]
    mov esi, XDG_TOPLEVEL_SET_TITLE
    mov rdx, r13
    call wl_set_str
.no_t:
    mov dword [rbx + WL_BUSY0 + r14*4], 1
    mov rdi, [rbx + WL_SURF]
    call PLT.wl_proxy_get_version
    sub rsp, 16
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov rdi, [rbx + WL_SURF]
    mov esi, WL_SURFACE_ATTACH
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    mov r9, [rbx + WL_BUF0 + r14*8]
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 16
    mov rdi, [rbx + WL_SURF]
    call PLT.wl_proxy_get_version
    sub rsp, 32
    mov qword [rsp], 0
    mov edx, [rbx + WL_W]
    mov [rsp + 8], rdx
    mov edx, [rbx + WL_H]
    mov [rsp + 16], rdx
    mov rdi, [rbx + WL_SURF]
    mov esi, WL_SURFACE_DAMAGE_BUFFER
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    xor r9d, r9d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 32
    mov rdi, [rbx + WL_SURF]
    call PLT.wl_proxy_get_version
    mov rdi, [rbx + WL_SURF]
    mov esi, WL_SURFACE_COMMIT
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    mov rdi, [rbx + WL_DPY]
    call PLT.wl_display_flush
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fv_wl_present_xrgb

include 'fermi_viewer_wl_p4.inc'

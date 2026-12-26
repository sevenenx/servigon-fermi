; fermi_viewer_x11_p2.inc - X11 fallback + present, poll_closed, close

.fallback:
    mov rdi, [rbx + X1_IMG]
    test rdi, rdi
    jz .mk_sw
    mov qword [rdi + XIMG_DATA], 0
    call qword [rdi + XIMG_DESTROY]
    mov qword [rbx + X1_IMG], 0
.mk_sw:
    mov eax, [rsp]
    mov ecx, [rsp + 4]
    imul rdi, rax, 1
    imul rdi, rcx
    mov esi, 4
    call PLT.calloc
    sub rsp, 32
    mov edx, [rsp + 32]
    mov [rsp], rdx
    mov edx, [rsp + 36]
    mov [rsp + 8], rdx
    mov qword [rsp + 16], 32
    mov qword [rsp + 24], 0
    mov rdi, r12
    mov rsi, [rsp + 32 + 16]    ; vis
    mov edx, [rsp + 32 + 24]    ; depth
    mov ecx, X11_ZPIXMAP
    xor r8d, r8d
    mov r9, rax
    call PLT.XCreateImage
    add rsp, 32
    mov [rbx + X1_IMG], rax
.flush:
    mov rdi, r12
    call PLT.XFlush
    mov rax, rbx
    jmp .ret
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
pendfunc fv_x11_open

; void fv_x11_present_xrgb(w, xrgb, title)
pfunc fv_x11_present_xrgb
    push rbx
    push r12
    test rdi, rdi
    jz .done
    cmp dword [rdi + X1_CLOSED], 0
    jne .done
    mov rax, [rdi + X1_IMG]
    test rax, rax
    jz .done
    mov rbx, rdi
    mov r12, rdx                ; title
    mov rdi, [rax + XIMG_DATA]
    mov eax, [rbx + X1_W]
    mov ecx, [rbx + X1_H]
    imul rdx, rax, 4
    imul rdx, rcx
    call PLT.memcpy
    test r12, r12
    jz .put
    mov rdi, [rbx + X1_DPY]
    mov rsi, [rbx + X1_WIN]
    mov rdx, r12
    call PLT.XStoreName
.put:
    cmp dword [rbx + X1_USE_SHM], 0
    je .put_sw
    sub rsp, 48
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov eax, [rbx + X1_W]
    mov [rsp + 16], rax
    mov eax, [rbx + X1_H]
    mov [rsp + 24], rax
    mov qword [rsp + 32], 0
    mov rdi, [rbx + X1_DPY]
    mov rsi, [rbx + X1_WIN]
    mov rdx, [rbx + X1_GC]
    mov rcx, [rbx + X1_IMG]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.XShmPutImage
    add rsp, 48
    jmp .fl
.put_sw:
    sub rsp, 32
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov eax, [rbx + X1_W]
    mov [rsp + 16], rax
    mov eax, [rbx + X1_H]
    mov [rsp + 24], rax
    mov rdi, [rbx + X1_DPY]
    mov rsi, [rbx + X1_WIN]
    mov rdx, [rbx + X1_GC]
    mov rcx, [rbx + X1_IMG]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.XPutImage
    add rsp, 32
.fl:
    mov rdi, [rbx + X1_DPY]
    call PLT.XFlush
.done:
    pop r12
    pop rbx
    pret
pendfunc fv_x11_present_xrgb

include 'fermi_viewer_x11_p3.inc'

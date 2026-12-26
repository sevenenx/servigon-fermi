; fermi_viewer_x11_p3.inc - fv_x11_poll_closed & fv_x11_close

; int fv_x11_poll_closed(w)
pfunc fv_x11_poll_closed
    push rbx
    sub rsp, 200                ; 8+200 = 208 aligned; [rsp..191]=XEvent
    mov eax, 1
    test rdi, rdi
    jz .ret
    mov rbx, rdi
.ev_l:
    mov rdi, [rbx + X1_DPY]
    call PLT.XPending
    test eax, eax
    jz .done
    mov rdi, [rbx + X1_DPY]
    mov rsi, rsp
    call PLT.XNextEvent
    mov eax, [rsp + XEV_TYPE]
    cmp eax, X11_CLIENT_MSG
    jne .chk_key
    mov rax, [rsp + XEV_DATA_L0]
    cmp rax, [rbx + X1_WM_DEL]
    jne .ev_l
    mov dword [rbx + X1_CLOSED], 1
    jmp .ev_l
.chk_key:
    cmp eax, X11_KEYPRESS
    jne .ev_l
    mov dword [rbx + X1_CLOSED], 1
    jmp .ev_l
.done:
    mov eax, [rbx + X1_CLOSED]
.ret:
    add rsp, 200
    pop rbx
    pret
pendfunc fv_x11_poll_closed

; void fv_x11_close(w)
pfunc fv_x11_close
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov rbx, rdi
    cmp dword [rbx + X1_USE_SHM], 0
    je .no_shm
    mov rdi, [rbx + X1_DPY]
    lea rsi, [rbx + X1_SHMINFO]
    call PLT.XShmDetach
    mov rdi, [rbx + X1_IMG]
    test rdi, rdi
    jz .dt_shm
    mov qword [rdi + XIMG_DATA], 0
    call qword [rdi + XIMG_DESTROY]
.dt_shm:
    mov rdi, [rbx + X1_SHM_ADDR]
    call PLT.shmdt
    jmp .cl_gc
.no_shm:
    mov rdi, [rbx + X1_IMG]
    test rdi, rdi
    jz .cl_gc
    call qword [rdi + XIMG_DESTROY]
.cl_gc:
    mov rsi, [rbx + X1_GC]
    test rsi, rsi
    jz .cl_win
    mov rdi, [rbx + X1_DPY]
    call PLT.XFreeGC
.cl_win:
    mov rsi, [rbx + X1_WIN]
    test rsi, rsi
    jz .cl_dpy
    mov rdi, [rbx + X1_DPY]
    call PLT.XDestroyWindow
.cl_dpy:
    mov rdi, [rbx + X1_DPY]
    test rdi, rdi
    jz .cl_free
    call PLT.XCloseDisplay
.cl_free:
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc fv_x11_close

pic_noexec_stack

; =============================================================================
; libegl_fermi_p3.inc - Window & Pbuffer Surfaces for libEGL.so.1
; =============================================================================

pfunc eglCreateWindowSurface
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 160                ; [rsp+0..15]=XShmCreateImage args, [rsp+16..151]=wa(136B)
    mov rbx, rdi                ; d
    mov r12, rdx                ; win
    mov edi, 1
    mov esi, SZ_FEGL_SURF
    call PLT.calloc
    test rax, rax
    jz .done
    mov r13, rax                ; s
    mov [r13 + SURF_DPY], rbx
    mov dword [r13 + SURF_W], 640
    mov dword [r13 + SURF_H], 480
    mov dword [r13 + SURF_IS_WIN], 1
    test rbx, rbx
    jz .ret_s
    test r12, r12
    jz .ret_s
    cmp dword [rbx + DPY_IS_GBM], 0
    je .chk_x11
    cmp dword [r12 + GS_MAGIC], FGBM_SURF_MAGIC
    jne .ret_s
    mov [r13 + SURF_GBM_SURF], r12
    mov eax, [r12 + GS_W]
    mov [r13 + SURF_W], eax
    mov eax, [r12 + GS_H]
    mov [r13 + SURF_H], eax
    jmp .ret_s
.chk_x11:
    cmp dword [rbx + DPY_IS_X11], 0
    je .ret_s
    mov r14, [rbx + DPY_NATIVE]
    test r14, r14
    jz .ret_s
    mov [r13 + SURF_XWIN], r12
    mov rdi, r14
    mov rsi, r12
    lea rdx, [rsp + 16]
    call PLT.XGetWindowAttributes
    test eax, eax
    jz .mk_gc
    mov eax, [rsp + 16 + XWA_W]
    mov [r13 + SURF_W], eax
    mov eax, [rsp + 16 + XWA_H]
    mov [r13 + SURF_H], eax
.mk_gc:
    mov rdi, r14
    mov rsi, r12
    xor edx, edx
    xor ecx, ecx
    call PLT.XCreateGC
    mov [r13 + SURF_XGC], rax
    mov rdi, r14
    call PLT.XShmQueryExtension
    test eax, eax
    jz .ret_s
    movsxd rax, dword [r14 + XDPY_DEF_SCR]
    shl rax, 7                  ; sizeof(Screen) = 128
    add rax, [r14 + XDPY_SCREENS]
    mov rdi, r14
    mov rsi, [rax + XSCR_ROOT_VIS]
    mov edx, [rax + XSCR_ROOT_DEPTH]
    mov ecx, X_ZPIXMAP
    xor r8d, r8d
    lea r9, [r13 + SURF_XSHM]
    mov eax, [r13 + SURF_W]
    mov [rsp], rax
    mov eax, [r13 + SURF_H]
    mov [rsp + 8], rax
    call PLT.XShmCreateImage
    mov [r13 + SURF_XIMG], rax
    test rax, rax
    jz .ret_s
    mov esi, [r13 + SURF_W]
    mov eax, [r13 + SURF_H]
    imul rsi, rax
    shl rsi, 2
    xor edi, edi                ; IPC_PRIVATE
    mov edx, IPC_CREAT_0600
    call PLT.shmget
    mov [r13 + SURF_XSHM + XSHM_SHMID], eax
    test eax, eax
    js .ret_s
    mov edi, eax
    xor esi, esi
    xor edx, edx
    call PLT.shmat
    mov [r13 + SURF_XSHM + XSHM_SHMADDR], rax
    mov rcx, [r13 + SURF_XIMG]
    mov [rcx + XIMG_DATA], rax
    mov dword [r13 + SURF_XSHM + XSHM_RDONLY], X_FALSE
    mov rdi, r14
    lea rsi, [r13 + SURF_XSHM]
    call PLT.XShmAttach
    test eax, eax
    jz .ret_s
    mov edi, [r13 + SURF_XSHM + XSHM_SHMID]
    xor esi, esi                ; IPC_RMID
    xor edx, edx
    call PLT.shmctl
    mov dword [r13 + SURF_USE_XSHM], 1
.ret_s:
    mov rax, r13
.done:
    add rsp, 160
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc eglCreateWindowSurface

pfunc eglCreatePbufferSurface
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rdx
    mov edi, 1
    mov esi, SZ_FEGL_SURF
    call PLT.calloc
    test rax, rax
    jz .done
    mov [rax + SURF_DPY], rbx
    mov dword [rax + SURF_W], 640
    mov dword [rax + SURF_H], 480
    test r12, r12
    jz .done
.loop:
    mov ecx, [r12]
    cmp ecx, EGL_NONE
    je .done
    cmp ecx, EGL_WIDTH
    jne .chk_h
    mov edx, [r12 + 4]
    mov [rax + SURF_W], edx
    jmp .next
.chk_h:
    cmp ecx, EGL_HEIGHT
    jne .next
    mov edx, [r12 + 4]
    mov [rax + SURF_H], edx
.next:
    add r12, 8
    jmp .loop
.done:
    pop r12
    pop rbx
    pret
pendfunc eglCreatePbufferSurface

pfunc eglQuerySurface
    test rsi, rsi
    jz .false
    test rcx, rcx
    jz .false
    cmp edx, EGL_WIDTH
    jne .chk_h
    mov eax, [rsi + SURF_W]
    jmp .store
.chk_h:
    cmp edx, EGL_HEIGHT
    jne .zero
    mov eax, [rsi + SURF_H]
    jmp .store
.zero:
    xor eax, eax
.store:
    mov [rcx], eax
    mov eax, EGL_TRUE
    pret
.false:
    xor eax, eax
    pret
pendfunc eglQuerySurface

pfunc eglSwapInterval
    mov eax, EGL_TRUE
    pret
pendfunc eglSwapInterval

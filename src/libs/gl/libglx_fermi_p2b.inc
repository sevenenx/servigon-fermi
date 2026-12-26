; =============================================================================
; libglx_fermi_p2b.inc - _init_target (Part 2: X11 XShm Surface Attachment)
; =============================================================================

.chk_xshm:
    test r12, r12
    jz .ok
    test r13, r13
    jz .ok
    cmp dword [rbx + CTX_USE_XSHM], 0
    je .setup_xshm
    cmp [rbx + CTX_WIN], r13
    jne .setup_xshm
    cmp [rbx + CTX_DPY], r12
    je .ok
.setup_xshm:
    mov rdi, rbx
    call _xshm_free
    mov [rbx + CTX_DPY], r12
    mov [rbx + CTX_WIN], r13
    mov rdi, r12
    mov rsi, r13
    xor edx, edx
    xor ecx, ecx
    call PLT.XCreateGC
    mov [rbx + CTX_XGC], rax
    mov rdi, r12
    call PLT.XShmQueryExtension
    test eax, eax
    jz .ok
    mov rdi, r12
    call PLT.XDefaultScreen
    mov [rsp + 176], eax        ; scr
    mov rdi, r12
    mov esi, eax
    call PLT.XDefaultVisual
    mov [rsp + 184], rax        ; vis
    mov rdi, r12
    mov esi, [rsp + 176]
    call PLT.XDefaultDepth
    mov edx, eax                ; depth
    mov rdi, r12
    mov rsi, [rsp + 184]
    mov ecx, ZPIXMAP
    xor r8d, r8d
    lea r9, [rbx + CTX_XSHM]
    mov [rsp], r14
    mov [rsp + 8], r15
    call PLT.XShmCreateImage
    mov [rbx + CTX_XIMG], rax
    test rax, rax
    jz .ok
    mov rax, r14
    imul rax, r15
    shl rax, 2
    mov edi, IPC_PRIVATE
    mov rsi, rax
    mov edx, IPC_CREAT_0666
    call PLT.shmget
    mov [rbx + CTX_XSHM + XSHM_SHMID], eax
    test eax, eax
    js .ok
    mov edi, eax
    xor esi, esi
    xor edx, edx
    call PLT.shmat
    mov [rbx + CTX_XSHM + XSHM_ADDR], rax
    mov rcx, [rbx + CTX_XIMG]
    mov [rcx + XIMG_DATA], rax
    mov dword [rbx + CTX_XSHM + XSHM_RO], 0
    lea rdi, [_xshm_eh]
    call PLT.XSetErrorHandler
    mov [rsp + 184], rax        ; old_eh
    mov dword [g_xshm_err], 0
    mov rdi, r12
    lea rsi, [rbx + CTX_XSHM]
    call PLT.XShmAttach
    test eax, eax
    jz .rest_eh
    mov rdi, r12
    xor esi, esi
    call PLT.XSync
    cmp dword [g_xshm_err], 0
    jne .rest_eh
    mov dword [rbx + CTX_USE_XSHM], 1
.rest_eh:
    mov rdi, [rsp + 184]
    call PLT.XSetErrorHandler
    mov edi, [rbx + CTX_XSHM + XSHM_SHMID]
    mov esi, IPC_RMID
    xor edx, edx
    call PLT.shmctl
    cmp dword [rbx + CTX_USE_XSHM], 0
    jne .ok
    mov rdi, [rbx + CTX_XSHM + XSHM_ADDR]
    call PLT.shmdt
    mov rdi, [rbx + CTX_XIMG]
    mov qword [rdi + XIMG_DATA], 0
    call PLT.XDestroyImage
    mov qword [rbx + CTX_XIMG], 0
.ok:
    xor eax, eax
.out:
    add rsp, 216
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _init_target

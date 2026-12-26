; =============================================================================
; libegl_fermi_p5.inc - DestroyContext, DestroySurface & Terminate
; =============================================================================

pfunc eglDestroyContext
    push rbx
    push r12
    test rsi, rsi
    jz .ok
    mov rbx, rsi
    cmp [g_fgl_cur], rbx
    jne .f_bufs
    mov qword [g_fgl_cur], 0
.f_bufs:
    xor r12d, r12d
.lb:
    imul rax, r12, SZ_FGL_BUF
    mov rdi, [rbx + CTX_BUFS + rax + BUF_CPU_DATA]
    call PLT.free
    inc r12d
    cmp r12d, FGL_MAX_OBJS
    jb .lb
    xor r12d, r12d
.ls:
    mov rax, r12
    shl rax, 5
    mov rdi, [rbx + CTX_SHDRS + rax + SHDR_SRC]
    call PLT.free
    mov rax, r12
    shl rax, 5
    mov rdi, [rbx + CTX_SHDRS + rax + SHDR_PROG]
    call PLT.free
    inc r12d
    cmp r12d, FGL_MAX_SHDRS
    jb .ls
    xor r12d, r12d
.lp:
    imul rax, r12, SZ_FGL_PROG
    mov rdi, [rbx + CTX_PROGS + rax + PROG_VP]
    call PLT.free
    imul rax, r12, SZ_FGL_PROG
    mov rdi, [rbx + CTX_PROGS + rax + PROG_FP]
    call PLT.free
    inc r12d
    cmp r12d, FGL_MAX_PROGS
    jb .lp
    mov rdi, [rbx + CTX_READ_CACHE]
    call PLT.free
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
.ok:
    mov eax, EGL_TRUE
    pop r12
    pop rbx
    pret
pendfunc eglDestroyContext

pfunc eglDestroySurface
    push rbx
    push r12
    test rsi, rsi
    jz .ok
    mov rbx, rsi
    xor r12d, r12d
    mov rax, [rbx + SURF_DPY]
    test rax, rax
    jz .chk_prime
    mov r12, [rax + DPY_NATIVE]
    test r12, r12
    jz .chk_prime
    cmp dword [rbx + SURF_USE_XSHM], 0
    je .chk_gc
    mov rdi, r12
    lea rsi, [rbx + SURF_XSHM]
    call PLT.XShmDetach
    mov rdi, [rbx + SURF_XIMG]
    mov qword [rdi + XIMG_DATA], 0
    mov rax, [rdi + XIMG_DESTROY]
    call rax
    mov rdi, [rbx + SURF_XSHM + XSHM_SHMADDR]
    call PLT.shmdt
.chk_gc:
    mov rsi, [rbx + SURF_XGC]
    test rsi, rsi
    jz .chk_prime
    mov rdi, r12
    call PLT.XFreeGC
.chk_prime:
    mov rax, [g_fgl_cur]
    xor edi, edi
    test rax, rax
    jz .pfini
    mov rdi, [rax + CTX_GPU]
.pfini:
    lea rsi, [rbx + SURF_PRIME]
    call PLT.fermi_prime_fini
    mov rdi, rbx
    call PLT.free
.ok:
    mov eax, EGL_TRUE
    pop r12
    pop rbx
    pret
pendfunc eglDestroySurface

pfunc eglTerminate
    call PLT.free
    mov eax, EGL_TRUE
    pret
pendfunc eglTerminate

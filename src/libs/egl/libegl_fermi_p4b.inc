; =============================================================================
; libegl_fermi_p4b.inc - eglSwapBuffers for libEGL.so.1
; =============================================================================

pfunc eglSwapBuffers
    push rbx
    push r12
    sub rsp, 48                 ; 5 stack args for XShmPutImage
    mov rbx, rsi                ; s
    mov r12, [g_fgl_cur]
    test r12, r12
    jz .fail
    mov rdi, r12
    call fgl_flush_frame
    test eax, eax
    jnz .fail
    test rbx, rbx
    jz .ok
    mov rsi, [rbx + SURF_GBM_SURF]
    test rsi, rsi
    jz .chk_x11
    mov rdi, r12
    lea rdx, [rbx + SURF_PRIME]
    call PLT.fegl_swap_gbm_surface
    test eax, eax
    jnz .fail
    jmp .ok
.chk_x11:
    cmp dword [rbx + SURF_IS_WIN], 0
    je .ok
    cmp dword [rbx + SURF_USE_XSHM], 0
    je .ok
    mov rax, [rbx + SURF_DPY]
    test rax, rax
    jz .ok
    cmp qword [rax + DPY_NATIVE], 0
    je .ok
    cmp dword [rbx + SURF_PRIME + PRIME_READY], 0
    jne .present
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [rbx + SURF_PRIME]
    mov edx, [rbx + SURF_W]
    mov ecx, edx
    mov r8d, [rbx + SURF_H]
    xor r9d, r9d
    lea rax, [r12 + CTX_SHADER_DIR]
    mov [rsp], rax
    call PLT.fermi_prime_init
.present:
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [rbx + SURF_PRIME]
    mov rdx, [r12 + CTX_ST3D + ST3D_FB_VA]
    mov rax, [rbx + SURF_XIMG]
    mov rcx, [rax + XIMG_DATA]
    call PLT.fermi_prime_present_xrgb
    mov rax, [rbx + SURF_DPY]
    mov rdi, [rax + DPY_NATIVE]
    mov rsi, [rbx + SURF_XWIN]
    mov rdx, [rbx + SURF_XGC]
    mov rcx, [rbx + SURF_XIMG]
    xor r8d, r8d
    xor r9d, r9d
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov eax, [rbx + SURF_W]
    mov [rsp + 16], rax
    mov eax, [rbx + SURF_H]
    mov [rsp + 24], rax
    mov qword [rsp + 32], 0
    call PLT.XShmPutImage
    mov rax, [rbx + SURF_DPY]
    mov rdi, [rax + DPY_NATIVE]
    call PLT.XFlush
.ok:
    mov eax, EGL_TRUE
    jmp .done
.fail:
    xor eax, eax
.done:
    add rsp, 48
    pop r12
    pop rbx
    pret
pendfunc eglSwapBuffers

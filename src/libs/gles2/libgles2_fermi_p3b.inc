; =============================================================================
; libgles2_fermi_p3b.inc - Framebuffer Objects for libGLESv2.so.2
; =============================================================================

pfunc glGenFramebuffers
    push rbx
    push r12
    mov ebx, edi
    mov r12, rsi
    call PLT.fgl_get_current_ctx
    mov rcx, rax
    xor r8d, r8d
.loop:
    cmp r8d, ebx
    jge .done
    test rcx, rcx
    jz .zero
    mov eax, [rcx + CTX_NEXT_FBO]
    lea r9d, [rax + 1]
    mov [rcx + CTX_NEXT_FBO], r9d
    xor edx, edx
    mov r10d, FGL_MAX_FBOS - 1
    div r10d
    inc edx
    mov [r12 + r8*4], edx
    jmp .next
.zero:
    mov dword [r12 + r8*4], 0
.next:
    inc r8d
    jmp .loop
.done:
    pop r12
    pop rbx
    pret
pendfunc glGenFramebuffers

pfunc glDeleteFramebuffers
    pret
pendfunc glDeleteFramebuffers

pfunc glBindFramebuffer
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, esi                ; fbo
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, FGL_MAX_FBOS
    jae .done
    mov r12, rax                ; c
    mov r13d, [r12 + CTX_BOUND_FBO]
    cmp r13d, ebx
    je .done
    mov rdi, r12
    call PLT.fgl_flush_frame
    test r13d, r13d
    jz .set
    mov rdi, r12
    mov esi, r13d
    call PLT.fgl_sync_fbo_to_tex
.set:
    mov [r12 + CTX_BOUND_FBO], ebx
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindFramebuffer

pfunc glFramebufferTexture2D
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov ebx, ecx                ; tex
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov r12, rax                ; c
    mov eax, [r12 + CTX_BOUND_FBO]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_FBOS
    jae .done
    test ebx, ebx
    jz .done
    cmp ebx, FGL_MAX_OBJS
    jae .done
    imul rax, rax, SZ_FGL_FBO
    lea r13, [r12 + CTX_FBOS + rax]
    mov [r13 + FBO_TEX_ID], ebx
    mov rax, rbx
    shl rax, 4
    mov r14d, [r12 + CTX_TEXS + rax + TEX_W]
    test r14d, r14d
    jnz .got_w
    mov r14d, 256
.got_w:
    mov r15d, [r12 + CTX_TEXS + rax + TEX_H]
    test r15d, r15d
    jnz .got_h
    mov r15d, 256
.got_h:
    cmp dword [r13 + FBO_READY], 0
    je .init_fbo
    cmp [r13 + FBO_W], r14d
    jne .init_fbo
    cmp [r13 + FBO_H], r15d
    je .done
.init_fbo:
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [r13 + FBO_ST3D]
    mov edx, r14d
    mov ecx, r15d
    lea r8, [r12 + CTX_SHADER_DIR]
    call PLT.fermi_3d_init
    test eax, eax
    jnz .done
    mov [r13 + FBO_W], r14d
    mov [r13 + FBO_H], r15d
    mov dword [r13 + FBO_READY], 1
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glFramebufferTexture2D

pfunc glCheckFramebufferStatus
    mov eax, GL_FRAMEBUFFER_COMPLETE
    pret
pendfunc glCheckFramebufferStatus

; =============================================================================
; libgles2_webgl2.inc - v5.1 WebGL 2 / GLES 3.0 Sync, Blit & DrawBuffers Exports
; =============================================================================

GL_ALREADY_SIGNALED    = 0x911A
GL_CONDITION_SATISFIED = 0x911C

pfunc glFenceSync
    push rbx
    sub rsp, 8
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .ok
    mov rdi, rax
    call PLT.fgl_flush_frame
.ok:
    mov eax, 0x51594E43         ; non-NULL opaque sync token ('SYNC')
    add rsp, 8
    pop rbx
    pret
pendfunc glFenceSync

pfunc glClientWaitSync
    push rbx
    sub rsp, 8
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .sig
    mov rbx, rax
    mov rdi, rbx
    call PLT.fgl_flush_frame
    mov rdi, [rbx + CTX_GPU]
    test rdi, rdi
    jz .sig
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
.sig:
    mov eax, GL_ALREADY_SIGNALED
    add rsp, 8
    pop rbx
    pret
pendfunc glClientWaitSync

pfunc glWaitSync
    pret
pendfunc glWaitSync

pfunc glDeleteSync
    pret
pendfunc glDeleteSync

pfunc glIsSync
    xor eax, eax
    cmp rdi, 0x51594E43
    sete al
    pret
pendfunc glIsSync

pfunc glBlitFramebuffer
    push rbx
    sub rsp, 8
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rdi, rax
    call PLT.fgl_flush_frame
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glBlitFramebuffer

pfunc glDrawBuffers
    pret
pendfunc glDrawBuffers

pfunc glRenderbufferStorageMultisample
    pret
pendfunc glRenderbufferStorageMultisample

pfunc glTexStorage2D
    pret
pendfunc glTexStorage2D

pfunc glGetStringi
    lea rax, [k_gl_empty]
    cmp edi, GL_EXTENSIONS
    jne .r
    test esi, esi
    jnz .r
    lea rax, [k_gl_exts]
.r: pret
pendfunc glGetStringi

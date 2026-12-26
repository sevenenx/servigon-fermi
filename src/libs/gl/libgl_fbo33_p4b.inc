; =============================================================================
; libgl_fbo33_p4b.inc - FramebufferTexture2D, DrawBuffers & CheckStatus
; =============================================================================

pfunc glFramebufferTexture2D
    push rbx
    push r12
    mov ebx, esi                ; att
    mov r12d, ecx               ; tid
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_BFBO]
    test ecx, ecx
    jz .r
    cmp r12d, FGL_MAX_TEX
    jae .r
    imul rcx, rcx, SZ_FBO
    lea rcx, [rax + CR_FBOS + rcx] ; f
    mov edx, ebx
    sub edx, GL_COLOR_ATTACHMENT0
    cmp edx, 4
    jae .dep
    mov [rcx + FBO_CTEX + rdx*4], r12d
    test r12d, r12d
    jz .r
    imul rdx, r12, SZ_TEX
    mov esi, [rax + CR_TEXS + rdx + TX_W]
    mov [rcx + FBO_W], esi
    mov esi, [rax + CR_TEXS + rdx + TX_H]
    mov [rcx + FBO_H], esi
    jmp .r
.dep:
    cmp ebx, GL_DEPTH_ATTACHMENT
    je .sd
    cmp ebx, GL_DEPTH_STENCIL_ATT
    jne .r
.sd:
    mov [rcx + FBO_DTEX], r12d
    test r12d, r12d
    jz .r
    cmp dword [rcx + FBO_W], 0
    jne .r
    imul rdx, r12, SZ_TEX
    mov esi, [rax + CR_TEXS + rdx + TX_W]
    mov [rcx + FBO_W], esi
    mov esi, [rax + CR_TEXS + rdx + TX_H]
    mov [rcx + FBO_H], esi
.r: pop r12
    pop rbx
    pret
pendfunc glFramebufferTexture2D

pfunc glDrawBuffers
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_BFBO]
    test ecx, ecx
    jz .r
    cmp ebx, 4
    jle .lo
    mov ebx, 4
.lo: cmp ebx, 1
    jge .st
    mov ebx, 1
.st: imul rcx, rcx, SZ_FBO
    mov [rax + CR_FBOS + rcx + FBO_NDB], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDrawBuffers

pfunc glCheckFramebufferStatus
    mov eax, GL_FRAMEBUFFER_COMPLETE
    pret
pendfunc glCheckFramebufferStatus

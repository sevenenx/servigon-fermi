; =============================================================================
; libgl_fbo33_p5b.inc - RenderbufferStorageMultisample & FramebufferRenderbuffer
; =============================================================================

pfunc glRenderbufferStorageMultisample
    push rbx
    push r12
    push r13
    push r14
    mov r12d, esi               ; samples
    mov r13d, edx               ; ifmt
    mov r14d, ecx               ; w
    mov ebx, r8d                ; h
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_BRBO]
    test ecx, ecx
    jz .r
    test r14d, r14d
    jle .r
    test ebx, ebx
    jle .r
    imul rcx, rcx, SZ_RBO
    lea rcx, [rax + CR_RBOS + rcx]
    mov [rcx + RBO_W], r14d
    mov [rcx + RBO_H], ebx
    mov [rcx + RBO_FMT], r13d
    mov eax, 1
    cmp r12d, 4
    jl .st_s
    mov eax, 4
.st_s:
    mov [rcx + RBO_SAMP], eax
    cmp r13d, GL_DEPTH_COMPONENT24
    je .r
    cmp r13d, GL_DEPTH24_STENCIL8
    je .r
    cmp r13d, GL_DEPTH_COMPONENT
    je .r
    cmp eax, 4
    jne .sz
    shl r14d, 1
    shl ebx, 1
.sz:
    lea eax, [r14d*4 + 63]
    and eax, -64
    lea edx, [ebx + 127]
    and edx, -128
    imul rax, rdx
    push rcx
    sub rsp, 8
    mov rdi, rax
    call PLT.fermi_bl_alloc
    add rsp, 8
    pop rcx
    mov [rcx + RBO_BLVA], rax
.r: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glRenderbufferStorageMultisample

pfunc glRenderbufferStorage
    mov r8d, ecx
    mov ecx, edx
    mov edx, esi
    mov esi, 1
    call glRenderbufferStorageMultisample
    pret
pendfunc glRenderbufferStorage

pfunc glFramebufferRenderbuffer
    push rbx
    push r12
    mov ebx, esi                ; att
    mov r12d, ecx               ; rid
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_BFBO]
    test ecx, ecx
    jz .r
    cmp r12d, FGL_MAX_RBOS
    jae .r
    imul rcx, rcx, SZ_FBO
    lea rcx, [rax + CR_FBOS + rcx]
    mov edx, ebx
    sub edx, GL_COLOR_ATTACHMENT0
    cmp edx, 4
    jae .dep
    mov [rcx + FBO_CRBO + rdx*4], r12d
    test r12d, r12d
    jz .r
    imul rdx, r12, SZ_RBO
    mov esi, [rax + CR_RBOS + rdx + RBO_W]
    mov [rcx + FBO_W], esi
    mov esi, [rax + CR_RBOS + rdx + RBO_H]
    mov [rcx + FBO_H], esi
    xor esi, esi
    cmp dword [rax + CR_RBOS + rdx + RBO_SAMP], 4
    sete sil
    mov [rcx + FBO_MSAA4], esi
    jmp .r
.dep:
    cmp ebx, GL_DEPTH_ATTACHMENT
    je .sd
    cmp ebx, GL_DEPTH_STENCIL_ATT
    jne .r
.sd: mov [rcx + FBO_DRBO], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glFramebufferRenderbuffer

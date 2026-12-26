; =============================================================================
; libgl_core45_p3b.inc - TexStorage2D/3D, TexImage3D, SubImage, TexBuf, CopyImg
; =============================================================================

pfunc glTexStorage2D
    sub rsp, 32
    xor esi, esi                ; lvl = 0
    mov qword [rsp], GL_RGBA
    mov qword [rsp + 8], GL_UNSIGNED_BYTE
    mov qword [rsp + 16], 0
    xor r9d, r9d
    call PLT.glTexImage2D
    add rsp, 32
    pret
pendfunc glTexStorage2D

pfunc glTexStorage3D
    sub rsp, 32
    mov edi, GL_TEXTURE_2D
    xor esi, esi
    xor r9d, r9d
    mov qword [rsp], GL_RGBA
    mov qword [rsp + 8], GL_UNSIGNED_BYTE
    mov qword [rsp + 16], 0
    call PLT.glTexImage2D
    add rsp, 32
    pret
pendfunc glTexStorage3D

pfunc glTexImage3D
    sub rsp, 32
    mov edi, GL_TEXTURE_2D
    mov r9d, [rbp + 16]         ; border
    mov rax, [rbp + 24]         ; fmt
    mov [rsp], rax
    mov rax, [rbp + 32]         ; ty
    mov [rsp + 8], rax
    mov rax, [rbp + 40]         ; px
    mov [rsp + 16], rax
    call PLT.glTexImage2D
    add rsp, 32
    pret
pendfunc glTexImage3D

pfunc glTexSubImage2D
    sub rsp, 32
    mov edx, GL_RGBA8
    mov ecx, r8d                ; w
    mov r8d, r9d                ; h
    xor r9d, r9d                ; border = 0
    mov rax, [rbp + 16]         ; fmt
    mov [rsp], rax
    mov rax, [rbp + 24]         ; ty
    mov [rsp + 8], rax
    mov rax, [rbp + 32]         ; px
    mov [rsp + 16], rax
    call PLT.glTexImage2D
    add rsp, 32
    pret
pendfunc glTexSubImage2D

pfunc glTexBuffer
    push rbx
    sub rsp, 40
    mov ebx, edx                ; buf
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGL_MAX_BUFS
    jae .r
    imul rcx, rbx, SZ_BUF
    mov rdx, [rax + CR_BUFS + rcx + BUF_CPU]
    test rdx, rdx
    jz .r
    mov rax, [rax + CR_BUFS + rcx + BUF_SIZE]
    shr rax, 2                  ; px_n
    test eax, eax
    jz .r
    cmp eax, 1024
    jbe .ok
    mov eax, 1024
.ok:
    mov edi, GL_TEXTURE_2D
    xor esi, esi
    mov ecx, eax                ; w
    mov [rsp + 16], rdx         ; px
    mov edx, GL_RGBA8
    mov r8d, 1                  ; h = 1
    xor r9d, r9d                ; border = 0
    mov qword [rsp], GL_RGBA
    mov qword [rsp + 8], GL_UNSIGNED_BYTE
    call PLT.glTexImage2D
.r: add rsp, 40
    pop rbx
    pret
pendfunc glTexBuffer

pfunc glCopyImageSubData
    push rbx
    push r12
    mov r12d, edi               ; sn
    call PLT.fglx_cur
    mov rbx, rax
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rbp + 16]         ; dn
    cmp r12d, FGL_MAX_TEX
    jae .r
    cmp ecx, FGL_MAX_TEX
    jae .r
    imul rdx, r12, SZ_TEX
    mov rsi, [rax + CR_TEXS + rdx + TX_BLVA]
    test rsi, rsi
    jz .r
    imul rcx, rcx, SZ_TEX
    mov rdx, [rax + CR_TEXS + rcx + TX_BLVA]
    test rdx, rdx
    jz .r
    movsxd rcx, dword [rbp + 64] ; w
    movsxd r8, dword [rbp + 72]  ; h
    imul rcx, r8
    shl rcx, 2
    mov rdi, [rbx + CTX_GPU]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
.r: pop r12
    pop rbx
    pret
pendfunc glCopyImageSubData

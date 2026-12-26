; =============================================================================
; libgl_core45_p6.inc - fgl_upload_px (HDR Float/RGBA/RGB/RG/R -> RGBA8 TIC)
; =============================================================================

; void fgl_upload_px(c, t, w, h, fmt, ty, px)
pfunc fgl_upload_px
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [0]=arg7, [8]=c, [16]=t, [24]=w, [28]=h, [32]=fmt, [36]=ty, [40]=n, [48]=rgba
    mov [rsp + 8], rdi          ; c
    mov [rsp + 16], rsi         ; t
    mov [rsp + 24], edx         ; w
    mov [rsp + 28], ecx         ; h
    mov [rsp + 32], r8d         ; fmt
    mov [rsp + 36], r9d         ; ty
    mov eax, edx
    mov ecx, ecx
    imul rax, rcx               ; n = w * h
    mov [rsp + 40], rax
    lea rdi, [rax*4]
    call PLT.malloc
    test rax, rax
    jz .done
    mov [rsp + 48], rax         ; rgba
    mov r12, rax                ; rgba
    mov r13, [rsp + 40]         ; n
    mov r14, [rbp + 16]         ; px
    cmp dword [rsp + 36], GL_FLOAT
    jne .not_flt
    ; Float -> RGBA8 clamp[0,1]*255+0.5
    mov eax, [rsp + 32]         ; fmt
    mov r15d, 1
    cmp eax, GL_RED
    je .f_nc
    mov r15d, 2
    cmp eax, GL_RG
    je .f_nc
    mov r15d, 3
    cmp eax, GL_RGB
    je .f_nc
    mov r15d, 4
.f_nc:
    movss xmm2, [k_f_zero]
    movss xmm3, [k_f_one]
    movss xmm4, [k_f_255]
    movss xmm5, [k_f_half]
    xor rbx, rbx                ; i = 0
.lfi:
    cmp rbx, r13
    jae .upload
    mov rax, rbx
    imul rax, r15               ; i * nc
    lea rdx, [r14 + rax*4]      ; &f[i*nc]
    lea rdi, [r12 + rbx*4]      ; &rgba[i*4]
    xor ecx, ecx                ; ch = 0..3
.lfch:
    cmp ecx, r15d
    jae .f_def
    movss xmm0, [rdx + rcx*4]
    jmp .f_clmp
.f_def:
    movaps xmm0, xmm2           ; 0.0f
    cmp ecx, 3
    jne .f_clmp
    movaps xmm0, xmm3           ; 1.0f
.f_clmp:
    maxss xmm0, xmm2
    minss xmm0, xmm3
    mulss xmm0, xmm4
    addss xmm0, xmm5
    cvttss2si eax, xmm0
    mov [rdi + rcx], al
    inc ecx
    cmp ecx, 4
    jb .lfch
    inc rbx
    jmp .lfi
.not_flt:
    mov eax, [rsp + 32]         ; fmt
    cmp eax, GL_RGBA
    je .cp4
    cmp eax, GL_BGRA
    jne .pack_u8
.cp4:
    mov rdi, r12
    mov rsi, r14
    lea rdx, [r13*4]
    call PLT.memcpy
    jmp .upload
.pack_u8:
    mov r15d, 1
    cmp eax, GL_RED
    je .u_nc
    mov r15d, 2
    cmp eax, GL_RG
    je .u_nc
    mov r15d, 3
.u_nc:
    xor rbx, rbx                ; i = 0
.lui:
    cmp rbx, r13
    jae .upload
    mov rax, rbx
    imul rax, r15
    lea rsi, [r14 + rax]        ; &s[i*nc]
    lea rdi, [r12 + rbx*4]      ; &rgba[i*4]
    mov al, [rsi]
    mov [rdi], al
    cmp r15d, 1
    jbe .u_g1
    mov al, [rsi + 1]
.u_g1:
    mov [rdi + 1], al
    xor eax, eax
    cmp r15d, 2
    jbe .u_b0
    mov al, [rsi + 2]
.u_b0:
    mov [rdi + 2], al
    mov byte [rdi + 3], 255
    inc rbx
    jmp .lui
.upload:
    mov rbx, [rsp + 16]         ; t
    mov rdi, [rbx + TX_L0]
    call PLT.free
    mov rax, [rsp + 48]
    mov [rbx + TX_L0], rax
    mov r12, [rsp + 8]          ; c
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [r12 + CTX_ST3D]
    mov edx, [rsp + 24]
    mov ecx, [rsp + 28]
    mov r8, rax
    mov r9d, [rbx + TX_LIN]
    lea rax, [rbx + TX_TIC]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    mov dword [rbx + TX_HTIC], 1
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_upload_px

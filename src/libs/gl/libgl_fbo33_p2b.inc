; =============================================================================
; libgl_fbo33_p2b.inc - glTexImage2D (Part 2: 2D Depth/RT/Color Upload)
; =============================================================================

.tex2d:
    mov dword [r12 + TX_TGT], GL_TEXTURE_2D
    mov eax, [rsp + 52]         ; ifmt
    cmp eax, GL_DEPTH_COMPONENT
    je .is_dep
    cmp eax, GL_DEPTH_COMPONENT24
    je .is_dep
    cmp eax, GL_DEPTH_COMPONENT32F
    je .is_dep
    cmp eax, GL_R32F
    je .is_dep
    cmp dword [rbp + 16], GL_DEPTH_COMPONENT
    jne .color2d
.is_dep:
    mov dword [r12 + TX_IS_DEP], 1
    mov dword [r12 + TX_FMT], FERMI_RT_FMT_R32F
    jmp .alloc_bl
.color2d:
    mov dword [r12 + TX_FMT], FERMI_RT_FMT_RGBA8
    mov rax, [rbp + 32]         ; px
    test rax, rax
    jnz .up_px
.alloc_bl:
    mov edi, r14d
    call PLT.fermi_adv_tile_mode
    mov [r12 + TX_TM], eax
    lea eax, [r13d*4 + 63]
    and eax, -64
    lea ecx, [r14d + 127]
    and ecx, -128
    imul rax, rcx
    mov rdi, rax
    call PLT.fermi_bl_alloc
    mov [r12 + TX_BLVA], rax
    mov dword [r12 + TX_HTIC], 0
    jmp .done
.up_px:
    mov rdi, rbx
    mov rsi, r12
    mov edx, r13d
    mov ecx, r14d
    mov r8d, [rbp + 16]         ; fmt
    mov r9d, [rbp + 24]         ; type
    mov [rsp], rax              ; px
    call PLT.fgl_upload_px
.done:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glTexImage2D

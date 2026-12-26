; =============================================================================
; libgl_fbo33_p3.inc - CompressedTex, GenerateMipmap, TIC & Framebuffers
; =============================================================================

pfunc glCompressedTexImage2D
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [0..23]=args7..9, [32..63]=at(32B)
    mov r12d, edx               ; ifmt
    mov r13d, ecx               ; w
    mov r14d, r8d               ; h
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    mov r15, [rbp + 24]         ; data
    test r15, r15
    jz .done
    test r13d, r13d
    jle .done
    test r14d, r14d
    jle .done
    mov ecx, [rax + CR_AUNIT]
    mov edx, [rax + CR_BTEX + rcx*4]
    test edx, edx
    jz .done
    cmp edx, FGL_MAX_TEX
    jae .done
    imul rdx, rdx, SZ_TEX
    lea rax, [rax + CR_TEXS + rdx] ; t
    cmp r12d, GL_RGTC1_UNORM
    jb .dxt
    cmp r12d, GL_RGTC2_SNORM
    ja .dxt
    mov rdi, rbx
    mov rsi, rax
    mov edx, r12d
    mov ecx, r13d
    mov r8d, r14d
    mov r9, r15
    call PLT.fgl_upload_rgtc
    jmp .done
.dxt:
    mov [rsp + 64], rax         ; save t
    mov r8d, FERMI_TEX_DXT1
    cmp r12d, GL_COMPRESSED_RGBA_DXT5
    jne .call_dxt
    mov r8d, FERMI_TEX_DXT5
.call_dxt:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, r13d
    mov ecx, r14d
    mov r9, r15
    movsxd r10, dword [rbp + 16] ; img_sz
    mov [rsp], r10
    mov r10d, [rax + TX_LIN]
    mov [rsp + 8], r10
    lea r10, [rsp + 32]
    mov [rsp + 16], r10
    call PLT.fermi_tex_upload_dxt
    test eax, eax
    jnz .done
    mov rax, [rsp + 64]
    mov [rax + TX_W], r13d
    mov [rax + TX_H], r14d
    mov ecx, [rsp + 32 + AT_TIC]
    mov [rax + TX_TIC], ecx
    mov rcx, [rsp + 32 + AT_BLVA]
    mov [rax + TX_BLVA], rcx
    mov dword [rax + TX_HTIC], 1
.done:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glCompressedTexImage2D

pfunc glGenerateMipmap
    push rbx
    push r12
    sub rsp, 48                 ; [0..7]=arg7, [16..47]=at
    mov r12d, edi
    call PLT.fglx_cur
    mov rbx, rax
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    cmp r12d, GL_TEXTURE_2D
    jne .done
    mov ecx, [rax + CR_AUNIT]
    mov edx, [rax + CR_BTEX + rcx*4]
    test edx, edx
    jz .done
    cmp edx, FGL_MAX_TEX
    jae .done
    imul rdx, rdx, SZ_TEX
    lea r12, [rax + CR_TEXS + rdx] ; t
    mov r8, [r12 + TX_L0]
    test r8, r8
    jz .done
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, [r12 + TX_W]
    mov ecx, [r12 + TX_H]
    mov r9d, 8
    lea rax, [rsp + 16]
    mov [rsp], rax
    call PLT.fermi_tex_upload_mips
    test eax, eax
    jnz .done
    mov eax, [rsp + 16 + AT_TIC]
    mov [r12 + TX_TIC], eax
    mov rax, [rsp + 16 + AT_BLVA]
    mov [r12 + TX_BLVA], rax
    mov eax, [rsp + 16 + AT_TM]
    mov [r12 + TX_TM], eax
    mov dword [r12 + TX_HTIC], 1
.done:
    add rsp, 48
    pop r12
    pop rbx
    pret
pendfunc glGenerateMipmap

pfunc fgl_tex_ensure_tic
    push rbx
    push r12
    sub rsp, 32
    mov rbx, rdi                ; c
    mov r12, rsi                ; t
    test r12, r12
    jz .def
    cmp dword [r12 + TX_USED], 0
    je .def
    cmp dword [r12 + TX_HTIC], 0
    jne .ret_t
    mov rdx, [r12 + TX_BLVA]
    test rdx, rdx
    jz .def
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov ecx, [r12 + TX_W]
    mov r8d, [r12 + TX_H]
    mov r9d, [r12 + TX_TM]
    mov eax, [r12 + TX_IS_DEP]
    mov [rsp], rax
    mov eax, [r12 + TX_IS_SHD]
    mov [rsp + 8], rax
    mov eax, [r12 + TX_LIN]
    mov [rsp + 16], rax
    lea rax, [r12 + TX_TIC]
    mov [rsp + 24], rax
    call PLT.fermi_tex_create_rt_view
    mov dword [r12 + TX_HTIC], 1
.ret_t:
    cmp dword [r12 + TX_HTIC], 0
    je .def
    mov eax, [r12 + TX_TIC]
    jmp .out
.def:
    mov eax, [rbx + CTX_DEF_TEX]
.out:
    add rsp, 32
    pop r12
    pop rbx
    pret
pendfunc fgl_tex_ensure_tic

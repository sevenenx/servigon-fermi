; =============================================================================
; libgl_fbo33_p2.inc - glTexParameteri & glTexImage2D (Part 1: Cube Face Path)
; =============================================================================

pfunc glTexParameteri
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi                ; target
    mov r12d, esi               ; pname
    mov r13d, edx               ; param
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_AUNIT]
    cmp ebx, GL_TEXTURE_CUBE_MAP
    je .cb
    mov edx, [rax + CR_BTEX + rcx*4]
    jmp .gt
.cb: mov edx, [rax + CR_BCUBE + rcx*4]
.gt: test edx, edx
    jz .r
    cmp edx, FGL_MAX_TEX
    jae .r
    imul rdx, rdx, SZ_TEX
    lea rcx, [rax + CR_TEXS + rdx]
    cmp r12d, GL_TEXTURE_MIN_FILTER
    je .flt
    cmp r12d, GL_TEXTURE_MAG_FILTER
    jne .cmp
.flt:
    xor edx, edx
    cmp r13d, GL_NEAREST
    setne dl
    mov [rcx + TX_LIN], edx
.cmp:
    cmp r12d, GL_TEXTURE_COMPARE_MODE
    jne .r
    cmp r13d, GL_COMPARE_REF_TO_TEX
    jne .r
    mov dword [rcx + TX_IS_SHD], 1
    mov dword [rcx + TX_HTIC], 0
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glTexParameteri

pfunc glTexImage2D
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [0..7]=arg7, [16..47]=at(32B), [48]=tgt, [52]=ifmt, [56]=w, [60]=h
    mov [rsp + 48], edi         ; target
    mov [rsp + 52], edx         ; ifmt
    mov [rsp + 56], ecx         ; w
    mov [rsp + 60], r8d         ; h
    mov r15d, esi               ; lvl
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r15d, r15d
    jnz .done
    mov r13d, [rsp + 56]        ; w
    mov r14d, [rsp + 60]        ; h
    test r13d, r13d
    jle .done
    test r14d, r14d
    jle .done
    mov r12, rax                ; k
    mov eax, [rsp + 48]         ; target
    mov ecx, [r12 + CR_AUNIT]
    cmp eax, GL_TEX_CUBE_POS_X
    jb .is2d
    cmp eax, GL_TEX_CUBE_NEG_Z
    ja .is2d
    mov edx, [r12 + CR_BCUBE + rcx*4]
    mov r15d, 1                 ; is_cf = 1
    jmp .got_id
.is2d:
    mov edx, [r12 + CR_BTEX + rcx*4]
    xor r15d, r15d              ; is_cf = 0
.got_id:
    test edx, edx
    jz .done
    cmp edx, FGL_MAX_TEX
    jae .done
    imul rdx, rdx, SZ_TEX
    lea r12, [r12 + CR_TEXS + rdx] ; t
    mov [r12 + TX_W], r13d
    mov [r12 + TX_H], r14d
    test r15d, r15d
    jz .tex2d
    ; Cubemap face upload
    mov r15d, [rsp + 48]
    sub r15d, GL_TEX_CUBE_POS_X ; f
    mov rdi, [r12 + TX_CUBEF + r15*8]
    call PLT.free
    mov rax, r13
    imul rax, r14
    shl rax, 2                  ; sz = w * h * 4
    mov [rsp + 64], rax
    mov rdi, rax
    call PLT.malloc
    mov [r12 + TX_CUBEF + r15*8], rax
    test rax, rax
    jz .cb_msk
    mov rsi, [rbp + 32]         ; px
    test rsi, rsi
    jz .cb_msk
    mov rdi, rax
    mov rdx, [rsp + 64]
    call PLT.memcpy
.cb_msk:
    mov ecx, r15d
    mov eax, 1
    shl eax, cl
    or [r12 + TX_CUBEM], eax
    mov dword [r12 + TX_TGT], GL_TEXTURE_CUBE_MAP
    cmp dword [r12 + TX_CUBEM], 0x3F
    jne .done
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, r13d
    lea rcx, [r12 + TX_CUBEF]
    lea r8, [rsp + 16]
    call PLT.fermi_tex_upload_cube
    test eax, eax
    jnz .done
    mov eax, [rsp + 16 + AT_TIC]
    mov [r12 + TX_TIC], eax
    mov rax, [rsp + 16 + AT_BLVA]
    mov [r12 + TX_BLVA], rax
    mov eax, [rsp + 16 + AT_TM]
    mov [r12 + TX_TM], eax
    mov dword [r12 + TX_HTIC], 1
    jmp .done

include 'libgl_fbo33_p2b.inc'

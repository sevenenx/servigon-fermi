; =============================================================================
; libgles2_fermi_p3.inc - Texture Objects for libGLESv2.so.2
; =============================================================================

pfunc glGenTextures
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
    mov eax, [rcx + CTX_NEXT_TEX]
    lea r9d, [rax + 1]
    mov [rcx + CTX_NEXT_TEX], r9d
    xor edx, edx
    mov r10d, FGL_MAX_OBJS - 1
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
pendfunc glGenTextures

pfunc glDeleteTextures
    pret
pendfunc glDeleteTextures

pfunc glActiveTexture
    pret
pendfunc glActiveTexture

pfunc glBindTexture
    push rbx
    sub rsp, 8
    mov ebx, esi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, FGL_MAX_OBJS
    jae .done
    mov [rax + CTX_BOUND_TEX], ebx
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glBindTexture

pfunc glTexParameteri
    pret
pendfunc glTexParameteri

pfunc glTexImage2D
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 32                 ; [rsp]=&slot arg, [rsp+16]=slot
    mov r12d, ecx               ; w
    mov r13d, r8d               ; h
    mov r14, [rbp + 32]         ; px (9th arg)
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rbx, rax                ; c
    mov eax, [rbx + CTX_BOUND_TEX]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_OBJS
    jae .done
    shl rax, 4
    lea rcx, [rbx + CTX_TEXS + rax]
    mov [rcx + TEX_W], r12d
    mov [rcx + TEX_H], r13d
    test r14, r14
    jz .done
    mov dword [rsp + 16], 0
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, r12d
    mov ecx, r13d
    mov r8, r14
    mov r9d, 1
    lea rax, [rsp + 16]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    test eax, eax
    jnz .done
    mov eax, [rbx + CTX_BOUND_TEX]
    shl rax, 4
    mov ecx, [rsp + 16]
    mov [rbx + CTX_TEXS + rax + TEX_SLOT], ecx
    mov dword [rbx + CTX_TEXS + rax + TEX_VALID], 1
.done:
    add rsp, 32
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glTexImage2D

include 'libgles2_fermi_p3b.inc'

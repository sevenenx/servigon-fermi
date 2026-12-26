; =============================================================================
; libgles2_fermi_p4b.inc - glReadPixels for libGLESv2.so.2
; =============================================================================

pfunc glReadPixels
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=x, [rsp+4]=y, [rsp+8]=w, [rsp+12]=h, [rsp+16]=px
    mov [rsp], edi
    mov [rsp + 4], esi
    mov [rsp + 8], edx
    mov [rsp + 12], ecx
    mov rax, [rbp + 16]         ; px (7th arg)
    mov [rsp + 16], rax
    test rax, rax
    jz .done
    test edx, edx
    jle .done
    test ecx, ecx
    jle .done
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rbx, rax                ; c
    mov rdi, rbx
    call PLT.fgl_flush_frame
    lea r14, [rbx + CTX_ST3D]
    mov eax, [rbx + CTX_BOUND_FBO]
    test eax, eax
    jz .got_st
    imul rax, rax, SZ_FGL_FBO
    lea rdx, [rbx + CTX_FBOS + rax]
    cmp dword [rdx + FBO_READY], 0
    je .got_st
    lea r14, [rdx + FBO_ST3D]
.got_st:
    mov eax, [r14 + ST3D_W]
    mov ecx, [r14 + ST3D_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .done
    mov r12, rax                ; buf
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r14
    mov rdx, r12
    call PLT.fermi_3d_read_rgba
    mov r13, [rsp + 16]         ; px
    xor r15d, r15d              ; row = 0
.rloop:
    cmp r15d, [rsp + 12]
    jge .free_buf
    mov eax, [rsp + 4]
    add eax, r15d               ; sy = y + row
    test eax, eax
    js .rnext
    cmp eax, [r14 + ST3D_H]
    jae .rnext
    mov ecx, [rsp]              ; x
    test ecx, ecx
    js .rnext
    mov r8d, [r14 + ST3D_W]
    cmp ecx, r8d
    jae .rnext
    mov edx, [rsp + 8]          ; w
    lea r9d, [ecx + edx]
    cmp r9d, r8d
    jbe .cw_ok
    mov edx, r8d
    sub edx, ecx
.cw_ok:
    ; src = buf + ((sy * st->width + x) * 4)
    imul rax, r8
    add rax, rcx
    shl rax, 2
    lea rsi, [r12 + rax]
    ; dst = px + row * w * 4
    mov eax, [rsp + 8]
    imul rax, r15
    shl rax, 2
    lea rdi, [r13 + rax]
    shl rdx, 2
    call PLT.memcpy
.rnext:
    inc r15d
    jmp .rloop
.free_buf:
    mov rdi, r12
    call PLT.free
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glReadPixels

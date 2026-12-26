; =============================================================================
; libgles2_fermi_p2.inc - State Flags & Buffer Objects for libGLESv2.so.2
; =============================================================================

pfunc glEnable
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, GL_CULL_FACE
    jne .b
    or dword [rax + CTX_FLAGS], 1
    jmp .done
.b:
    cmp ebx, GL_BLEND
    jne .d
    or dword [rax + CTX_FLAGS], 2
    jmp .done
.d:
    cmp ebx, GL_DEPTH_TEST
    jne .done
    or dword [rax + CTX_FLAGS], 4
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glEnable

pfunc glDisable
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, GL_CULL_FACE
    jne .b
    and dword [rax + CTX_FLAGS], -2
    jmp .done
.b:
    cmp ebx, GL_BLEND
    jne .d
    and dword [rax + CTX_FLAGS], -3
    jmp .done
.d:
    cmp ebx, GL_DEPTH_TEST
    jne .done
    and dword [rax + CTX_FLAGS], -5
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glDisable

pfunc glDepthMask
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test bl, bl
    jz .clr
    or dword [rax + CTX_FLAGS], 8
    jmp .done
.clr:
    and dword [rax + CTX_FLAGS], -9
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glDepthMask

pfunc glGenBuffers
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
    mov eax, [rcx + CTX_NEXT_BUF]
    lea r9d, [rax + 1]
    mov [rcx + CTX_NEXT_BUF], r9d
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
pendfunc glGenBuffers

pfunc glDeleteBuffers
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                ; n
    mov r12, rsi                ; bs
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test r12, r12
    jz .done
    mov r13, rax                ; c
    xor r14d, r14d              ; i
.loop:
    cmp r14d, ebx
    jge .done
    mov eax, [r12 + r14*4]
    test eax, eax
    jz .next
    cmp eax, FGL_MAX_OBJS
    jae .next
    imul rax, rax, SZ_FGL_BUF
    lea rcx, [r13 + CTX_BUFS + rax]
    mov rsi, [rcx + BUF_GPU_VA]
    test rsi, rsi
    jz .fcpu
    mov rdi, [r13 + CTX_GPU]
    call PLT.fermi_free
    mov eax, [r12 + r14*4]
    imul rax, rax, SZ_FGL_BUF
    lea rcx, [r13 + CTX_BUFS + rax]
.fcpu:
    mov rdi, [rcx + BUF_CPU_DATA]
    call PLT.free
    mov eax, [r12 + r14*4]
    imul rax, rax, SZ_FGL_BUF
    lea rcx, [r13 + CTX_BUFS + rax]
    mov qword [rcx], 0
    mov qword [rcx + 8], 0
    mov qword [rcx + 16], 0
.next:
    inc r14d
    jmp .loop
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDeleteBuffers

pfunc glBindBuffer
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp r12d, FGL_MAX_OBJS
    jae .done
    cmp ebx, GL_ARRAY_BUFFER
    jne .chk_ibo
    mov [rax + CTX_BOUND_VBO], r12d
    jmp .done
.chk_ibo:
    cmp ebx, GL_ELEMENT_ARRAY_BUFFER
    jne .done
    mov [rax + CTX_BOUND_IBO], r12d
.done:
    pop r12
    pop rbx
    pret
pendfunc glBindBuffer

include 'libgles2_fermi_p2b.inc'

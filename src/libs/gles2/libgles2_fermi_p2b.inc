; =============================================================================
; libgles2_fermi_p2b.inc - glBufferData & glBufferSubData for libGLESv2.so.2
; =============================================================================

pfunc glBufferData
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                ; t
    mov r12, rsi                ; sz
    mov r13, rdx                ; data
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test r12, r12
    jle .done
    mov r14, rax                ; c
    cmp ebx, GL_ARRAY_BUFFER
    jne .use_ibo
    mov eax, [r14 + CTX_BOUND_VBO]
    jmp .got_id
.use_ibo:
    mov eax, [r14 + CTX_BOUND_IBO]
.got_id:
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_OBJS
    jae .done
    imul rax, rax, SZ_FGL_BUF
    lea rbx, [r14 + CTX_BUFS + rax]
    mov rsi, [rbx + BUF_GPU_VA]
    test rsi, rsi
    jz .fcpu
    mov rdi, [r14 + CTX_GPU]
    call PLT.fermi_free
.fcpu:
    mov rdi, [rbx + BUF_CPU_DATA]
    call PLT.free
    mov rdi, [r14 + CTX_GPU]
    mov rsi, r12
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + BUF_GPU_VA], rax
    mov [rbx + BUF_SIZE], r12
    mov rdi, r12
    call PLT.malloc
    mov [rbx + BUF_CPU_DATA], rax
    test r13, r13
    jz .done
    test rax, rax
    jz .wr_gpu
    mov rdi, rax
    mov rsi, r13
    mov rdx, r12
    call PLT.memcpy
.wr_gpu:
    mov rsi, [rbx + BUF_GPU_VA]
    test rsi, rsi
    jz .done
    mov rdi, [r14 + CTX_GPU]
    mov rdx, r13
    mov rcx, r12
    call PLT.fermi_write
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBufferData

pfunc glBufferSubData
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov ebx, edi                ; t
    mov r12, rsi                ; off
    mov r13, rdx                ; sz
    mov r14, rcx                ; data
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test r14, r14
    jz .done
    test r13, r13
    jle .done
    mov r15, rax                ; c
    cmp ebx, GL_ARRAY_BUFFER
    jne .use_ibo
    mov eax, [r15 + CTX_BOUND_VBO]
    jmp .got_id
.use_ibo:
    mov eax, [r15 + CTX_BOUND_IBO]
.got_id:
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_OBJS
    jae .done
    imul rax, rax, SZ_FGL_BUF
    lea rbx, [r15 + CTX_BUFS + rax]
    lea rax, [r12 + r13]
    cmp rax, [rbx + BUF_SIZE]
    ja .done
    mov rdi, [rbx + BUF_CPU_DATA]
    test rdi, rdi
    jz .wr_gpu
    add rdi, r12
    mov rsi, r14
    mov rdx, r13
    call PLT.memcpy
.wr_gpu:
    mov rsi, [rbx + BUF_GPU_VA]
    test rsi, rsi
    jz .done
    add rsi, r12
    mov rdi, [r15 + CTX_GPU]
    mov rdx, r14
    mov rcx, r13
    call PLT.fermi_write
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBufferSubData

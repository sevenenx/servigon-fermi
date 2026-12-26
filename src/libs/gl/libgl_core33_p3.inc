; =============================================================================
; libgl_core33_p3.inc - glBufferSubData, VAOs, Attribs, Stencil & Blend
; =============================================================================

pfunc glBufferSubData
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12d, edi               ; tgt
    mov r13, rsi                ; off
    mov r14, rdx                ; sz
    mov r15, rcx                ; data
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    test r15, r15
    jz .done
    test r14, r14
    jle .done
    mov rdi, rax
    mov esi, r12d
    call _c33_tgt_buf
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_BUFS
    jae .done
    mov rcx, [rbx + CTX_CORE]
    imul rax, rax, SZ_BUF
    lea r12, [rcx + CR_BUFS + rax] ; b
    inc dword [r12 + BUF_GEN]
    lea rdx, [r13 + r14]
    cmp rdx, [r12 + BUF_SIZE]
    ja .done
    mov rdi, [r12 + BUF_CPU]
    test rdi, rdi
    jz .gpu_wr
    add rdi, r13
    mov rsi, r15
    mov rdx, r14
    call PLT.memcpy
.gpu_wr:
    mov rsi, [r12 + BUF_VA]
    test rsi, rsi
    jz .done
    add rsi, r13
    mov rdi, [rbx + CTX_GPU]
    mov rdx, r15
    mov rcx, r14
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

pfunc glGenVertexArrays
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov rbx, rax
    xor r14d, r14d
.li:
    cmp r14d, r12d
    jge .done
    mov dword [r13 + r14*4], 0
    mov ecx, 1
.lj:
    imul rax, rcx, SZ_VAO
    lea rdi, [rbx + CR_VAOS + rax]
    cmp dword [rdi + VAO_USED], 0
    je .found
    inc ecx
    cmp ecx, FGL_MAX_VAOS
    jb .lj
    jmp .ni
.found:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_VAO
    call PLT.memset
    pop rdi
    pop rcx
    mov dword [rdi + VAO_USED], 1
    mov [r13 + r14*4], ecx
.ni:
    inc r14d
    jmp .li
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGenVertexArrays

pfunc glDeleteVertexArrays
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rbx, rax
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov r14, rax
    xor r15d, r15d
.li:
    cmp r15d, r12d
    jge .done
    mov eax, [r13 + r15*4]
    test eax, eax
    jz .ni
    cmp eax, FGL_MAX_VAOS
    jae .ni
    imul rcx, rax, SZ_VAO
    lea rcx, [r14 + CR_VAOS + rcx]
    push rcx
    sub rsp, 8
    mov rsi, [rcx + VAO_PK_VA]
    test rsi, rsi
    jz .zv
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.zv:
    add rsp, 8
    pop rdi
    xor esi, esi
    mov edx, SZ_VAO
    call PLT.memset
.ni:
    inc r15d
    jmp .li
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDeleteVertexArrays

pfunc glBindVertexArray
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, FGL_MAX_VAOS
    jae .r
    mov [rax + CR_BVAO], ebx
    test ebx, ebx
    jz .r
    imul rcx, rbx, SZ_VAO
    mov edx, [rax + CR_VAOS + rcx + VAO_EBO]
    mov [rax + CR_BEBO], edx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glBindVertexArray

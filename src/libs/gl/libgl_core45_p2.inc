; =============================================================================
; libgl_core45_p2.inc - MapBufferRange, MapBuffer, UnmapBuffer, BindBuffersBase
; =============================================================================

pfunc glMapBufferRange
    push rbx
    push r12
    mov ebx, edi                ; tgt
    mov r12, rsi                ; off
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .null
    mov rdi, rax
    mov esi, ebx
    mov rbx, rax
    call _c45_tgt_buf
    test eax, eax
    jz .null
    cmp eax, FGL_MAX_BUFS
    jae .null
    imul rax, rax, SZ_BUF
    mov rax, [rbx + CR_BUFS + rax + BUF_CPU]
    test rax, rax
    jz .null
    add rax, r12
    jmp .r
.null:
    xor eax, eax
.r: pop r12
    pop rbx
    pret
pendfunc glMapBufferRange

pfunc glMapBuffer
    xor esi, esi
    xor edx, edx
    mov ecx, (GL_MAP_READ_BIT or GL_MAP_WRITE_BIT)
    call glMapBufferRange
    pret
pendfunc glMapBuffer

pfunc glUnmapBuffer
    push rbx
    push r12
    mov r12d, edi
    call PLT.fglx_cur
    mov rbx, rax
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .false
    mov rdi, rax
    mov esi, r12d
    mov r12, rax
    call _c45_tgt_buf
    test eax, eax
    jz .false
    cmp eax, FGL_MAX_BUFS
    jae .false
    imul rax, rax, SZ_BUF
    lea rdx, [r12 + CR_BUFS + rax]
    cmp dword [rdx + BUF_IS_GTT], 0
    jne .true
    mov rsi, [rdx + BUF_VA]
    test rsi, rsi
    jz .true
    mov rcx, [rdx + BUF_CPU]
    test rcx, rcx
    jz .true
    mov rdi, [rbx + CTX_GPU]
    mov rdx, [rdx + BUF_SIZE]
    xchg rdx, rcx
    call PLT.fermi_write
.true:
    mov eax, 1
    jmp .r
.false:
    xor eax, eax
.r: pop r12
    pop rbx
    pret
pendfunc glUnmapBuffer

pfunc glBindBuffersBase
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rcx, rcx
    jz .done
    mov ebx, edi                ; tgt
    mov r12d, esi               ; first
    mov r13d, edx               ; cnt
    mov r14, rcx                ; bufs
    xor r15d, r15d              ; i
.l: cmp r15d, r13d
    jge .done
    mov edi, ebx
    lea esi, [r12d + r15d]
    mov edx, [r14 + r15*4]
    call PLT.glBindBufferBase
    inc r15d
    jmp .l
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindBuffersBase

include 'libgl_core45_p2b.inc'

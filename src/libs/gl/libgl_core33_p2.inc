; =============================================================================
; libgl_core33_p2.inc - glGenBuffers, glDeleteBuffers & glBindBuffer
; =============================================================================

pfunc glGenBuffers
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi               ; n
    mov r13, rsi                ; ids
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov rbx, rax                ; k
    xor r14d, r14d              ; i
.li:
    cmp r14d, r12d
    jge .done
    mov dword [r13 + r14*4], 0
    mov ecx, 1                  ; j
.lj:
    imul rax, rcx, SZ_BUF
    lea rdi, [rbx + CR_BUFS + rax]
    cmp dword [rdi + BUF_USED], 0
    je .found
    inc ecx
    cmp ecx, FGL_MAX_BUFS
    jb .lj
    jmp .ni
.found:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_BUF
    call PLT.memset
    pop rdi
    pop rcx
    mov dword [rdi + BUF_USED], 1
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
pendfunc glGenBuffers

pfunc glDeleteBuffers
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
    mov r14, rax                ; k
    xor r15d, r15d              ; i
.li:
    cmp r15d, r12d
    jge .done
    mov eax, [r13 + r15*4]
    test eax, eax
    jz .ni
    cmp eax, FGL_MAX_BUFS
    jae .ni
    imul rcx, rax, SZ_BUF
    lea rcx, [r14 + CR_BUFS + rcx]
    push rcx
    sub rsp, 8
    cmp dword [rcx + BUF_IS_GTT], 0
    je .vram
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rcx + BUF_GTT]
    call PLT.fermi_gtt_free
    jmp .zbuf
.vram:
    mov rsi, [rcx + BUF_VA]
    test rsi, rsi
    jz .fcpu
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.fcpu:
    mov rax, [rsp + 8]
    mov rdi, [rax + BUF_CPU]
    call PLT.free
.zbuf:
    add rsp, 8
    pop rdi
    xor esi, esi
    mov edx, SZ_BUF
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
pendfunc glDeleteBuffers

pfunc glBindBuffer
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp r12d, FGL_MAX_BUFS
    jae .r
    cmp ebx, GL_ARRAY_BUFFER
    je .vbo
    cmp ebx, GL_ELEMENT_ARRAY_BUFFER
    je .ebo
    cmp ebx, GL_UNIFORM_BUFFER
    je .ubo
    cmp ebx, GL_SHADER_STORAGE_BUFFER
    je .ssbo
    cmp ebx, GL_DRAW_INDIRECT_BUFFER
    je .ind
    cmp ebx, GL_DISPATCH_INDIRECT_BUF
    jne .r
.ind: mov [rax + CR_BINDIR], r12d
    jmp .r
.vbo: mov [rax + CR_BVBO], r12d
    jmp .r
.ubo: mov [rax + CR_BUBO], r12d
    jmp .r
.ssbo: mov [rax + CR_BSSBO], r12d
    jmp .r
.ebo: mov [rax + CR_BEBO], r12d
    mov ecx, [rax + CR_BVAO]
    test ecx, ecx
    jz .r
    imul rcx, rcx, SZ_VAO
    mov [rax + CR_VAOS + rcx + VAO_EBO], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glBindBuffer

include 'libgl_core33_p2b.inc'

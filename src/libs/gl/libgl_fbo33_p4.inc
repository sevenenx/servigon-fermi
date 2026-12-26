; =============================================================================
; libgl_fbo33_p4.inc - Framebuffers Gen, Delete & Bind
; =============================================================================

pfunc glGenFramebuffers
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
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
    imul rax, rcx, SZ_FBO
    lea rdi, [rbx + CR_FBOS + rax]
    cmp dword [rdi + FBO_USED], 0
    je .ok
    inc ecx
    cmp ecx, FGL_MAX_FBOS
    jb .lj
    jmp .ni
.ok:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_FBO
    call PLT.memset
    pop rdi
    pop rcx
    mov dword [rdi + FBO_USED], 1
    mov dword [rdi + FBO_NDB], 1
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
pendfunc glGenFramebuffers

pfunc glDeleteFramebuffers
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov rbx, rax
    xor r14d, r14d
.li:
    cmp r14d, r12d
    jge .done
    mov eax, [r13 + r14*4]
    test eax, eax
    jz .ni
    cmp eax, FGL_MAX_FBOS
    jae .ni
    imul rax, rax, SZ_FBO
    lea rdi, [rbx + CR_FBOS + rax]
    xor esi, esi
    mov edx, SZ_FBO
    call PLT.memset
.ni:
    inc r14d
    jmp .li
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDeleteFramebuffers

pfunc glBindFramebuffer
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12d, edi               ; target
    mov r13d, esi               ; id
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp r13d, FGL_MAX_FBOS
    jae .r
    cmp r12d, GL_READ_FRAMEBUFFER
    jne .draw_f
    mov [rax + CR_BRFBO], r13d
    jmp .r
.draw_f:
    cmp [rax + CR_BFBO], r13d
    je .set_f
    cmp dword [rax + CR_N_ADV], 0
    je .set_f
    push rax
    sub rsp, 8
    mov rdi, rbx
    xor esi, esi
    call PLT.fgl_core_flush
    add rsp, 8
    pop rax
.set_f:
    mov [rax + CR_BFBO], r13d
    cmp r12d, GL_FRAMEBUFFER
    jne .r
    mov [rax + CR_BRFBO], r13d
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindFramebuffer

include 'libgl_fbo33_p4b.inc'
include 'libgl_fbo33_p5.inc'

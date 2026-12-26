; =============================================================================
; libgl_fbo33_p5.inc - Renderbuffers Gen, Delete & Bind
; =============================================================================

pfunc glGenRenderbuffers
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
    imul rax, rcx, SZ_RBO
    lea rdi, [rbx + CR_RBOS + rax]
    cmp dword [rdi + RBO_USED], 0
    je .ok
    inc ecx
    cmp ecx, FGL_MAX_RBOS
    jb .lj
    jmp .ni
.ok:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_RBO
    call PLT.memset
    pop rdi
    pop rcx
    mov dword [rdi + RBO_USED], 1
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
pendfunc glGenRenderbuffers

pfunc glDeleteRenderbuffers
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
    cmp eax, FGL_MAX_RBOS
    jae .ni
    imul rax, rax, SZ_RBO
    lea rdi, [rbx + CR_RBOS + rax]
    xor esi, esi
    mov edx, SZ_RBO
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
pendfunc glDeleteRenderbuffers

pfunc glBindRenderbuffer
    push rbx
    sub rsp, 8
    mov ebx, esi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, FGL_MAX_RBOS
    jae .r
    mov [rax + CR_BRBO], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glBindRenderbuffer

include 'libgl_fbo33_p5b.inc'
include 'libgl_fbo33_p6.inc'

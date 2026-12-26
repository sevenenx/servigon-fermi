; =============================================================================
; libgl_ffp_p2b.inc - glEnable
; =============================================================================

pfunc glEnable
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp ebx, GL_CULL_FACE
    je .b0
    cmp ebx, GL_BLEND
    je .b1
    cmp ebx, GL_DEPTH_TEST
    je .b2
    cmp ebx, GL_LIGHTING
    je .lit
    cmp ebx, GL_STENCIL_TEST
    jne .r
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov dword [rax + CR_STEN], 1
    jmp .r
.b0: or dword [rax + CTX_FLAGS], 1
    jmp .r
.b1: or dword [rax + CTX_FLAGS], 2
    jmp .r
.b2: or dword [rax + CTX_FLAGS], 4
    jmp .r
.lit: mov dword [rax + CTX_LIT_ON], 1
.r: add rsp, 8
    pop rbx
    pret
pendfunc glEnable

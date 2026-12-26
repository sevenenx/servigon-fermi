; =============================================================================
; libgl_prog33_p2b.inc - glGetShaderInfoLog & glDeleteShader
; =============================================================================

pfunc glGetShaderInfoLog
    test rdx, rdx
    jz .l
    mov dword [rdx], 0
.l: test rcx, rcx
    jz .r
    test esi, esi
    jle .r
    mov byte [rcx], 0
.r: pret
pendfunc glGetShaderInfoLog

pfunc glDeleteShader
    push rbx
    push r12
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGL_MAX_SH
    jae .r
    imul rcx, rbx, SZ_SH
    lea r12, [rax + CR_SH + rcx]
    mov rdi, [r12 + SH_SRC]
    call PLT.free
    mov rdi, r12
    xor esi, esi
    mov edx, SZ_SH
    call PLT.memset
.r: pop r12
    pop rbx
    pret
pendfunc glDeleteShader

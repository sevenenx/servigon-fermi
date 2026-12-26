; =============================================================================
; libgles2_prog_p2.inc - CompileShader, Create/Attach/LinkProgram (libGLESv2)
; =============================================================================

pfunc glCompileShader
    push rbx
    push r12
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    cmp ebx, FGL_MAX_SHDRS
    jae .done
    shl rbx, 5
    lea r12, [rax + CTX_SHDRS + rbx]
    cmp qword [r12 + SHDR_SRC], 0
    je .done
    cmp dword [r12 + SHDR_TYPE], GL_VERTEX_SHADER
    jne .mark_ok
    cmp qword [r12 + SHDR_PROG], 0
    jne .comp_vp
    mov edi, 1
    mov esi, SZ_FSC_PROG
    call PLT.calloc
    mov [r12 + SHDR_PROG], rax
.comp_vp:
    mov rcx, [r12 + SHDR_PROG]
    test rcx, rcx
    jz .done
    mov rdi, [r12 + SHDR_SRC]
    mov esi, FSC_STAGE_VP
    xor edx, edx
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
.mark_ok:
    mov dword [r12 + SHDR_COMPILED], 1
.done:
    pop r12
    pop rbx
    pret
pendfunc glCompileShader

pfunc glGetShaderiv
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13, rdx
    test r13, r13
    jz .done
    call PLT.fgl_get_current_ctx
    cmp r12d, GL_COMPILE_STATUS
    jne .zero
    test rax, rax
    jz .zero
    cmp ebx, FGL_MAX_SHDRS
    jae .zero
    shl rbx, 5
    cmp dword [rax + CTX_SHDRS + rbx + SHDR_COMPILED], 0
    je .zero
    mov dword [r13], GL_TRUE
    jmp .done
.zero:
    mov dword [r13], GL_FALSE
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetShaderiv

pfunc glGetShaderInfoLog
    test rdx, rdx
    jz .log
    mov dword [rdx], 0
.log:
    test rcx, rcx
    jz .done
    test esi, esi
    jle .done
    mov byte [rcx], 0
.done:
    pret
pendfunc glGetShaderInfoLog

pfunc glDeleteShader
    pret
pendfunc glDeleteShader

pfunc glCreateProgram
    push rbx
    push r12
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rbx, rax
    mov eax, [rbx + CTX_NEXT_PROG]
    lea ecx, [rax + 1]
    mov [rbx + CTX_NEXT_PROG], ecx
    xor edx, edx
    mov ecx, FGL_MAX_PROGS - 1
    div ecx
    lea r12d, [edx + 1]
    imul rax, r12, SZ_FGL_PROG
    mov rdi, [rbx + CTX_PROGS + rax + PROG_VP]
    call PLT.free
    imul rax, r12, SZ_FGL_PROG
    mov rdi, [rbx + CTX_PROGS + rax + PROG_FP]
    call PLT.free
    imul rax, r12, SZ_FGL_PROG
    lea rdi, [rbx + CTX_PROGS + rax]
    xor eax, eax
    mov ecx, SZ_FGL_PROG / 8    ; 2040 / 8 = 255
    rep stosq
    mov eax, r12d
.done:
    pop r12
    pop rbx
    pret
pendfunc glCreateProgram

pfunc glAttachShader
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    cmp ebx, FGL_MAX_PROGS
    jae .done
    test r12d, r12d
    jz .done
    cmp r12d, FGL_MAX_SHDRS
    jae .done
    mov rcx, r12
    shl rcx, 5
    imul rdx, rbx, SZ_FGL_PROG
    cmp dword [rax + CTX_SHDRS + rcx + SHDR_TYPE], GL_VERTEX_SHADER
    jne .fs
    mov [rax + CTX_PROGS + rdx + PROG_VS_ID], r12d
    jmp .done
.fs:
    mov [rax + CTX_PROGS + rdx + PROG_FS_ID], r12d
.done:
    pop r12
    pop rbx
    pret
pendfunc glAttachShader

pfunc glBindAttribLocation
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13, rdx
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    cmp ebx, FGL_MAX_PROGS
    jae .done
    cmp r12d, 8
    jae .done
    test r13, r13
    jz .done
    imul rcx, rbx, SZ_FGL_PROG
    shl r12, 5
    lea rdi, [rax + CTX_PROGS + rcx + PROG_ATTR_BIND]
    add rdi, r12
    mov rsi, r13
    mov edx, 31
    call PLT.strncpy
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindAttribLocation

; =============================================================================
; libgles2_prog_p4.inc - Program Queries, Locators, _set_u & Uniforms (Part 1)
; =============================================================================

pfunc glGetProgramiv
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
    cmp r12d, GL_LINK_STATUS
    jne .zero
    test rax, rax
    jz .zero
    cmp ebx, FGL_MAX_PROGS
    jae .zero
    imul rbx, rbx, SZ_FGL_PROG
    cmp dword [rax + CTX_PROGS + rbx + PROG_LINKED], 0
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
pendfunc glGetProgramiv

pfunc glGetProgramInfoLog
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
pendfunc glGetProgramInfoLog

pfunc glUseProgram
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, FGL_MAX_PROGS
    jae .done
    mov [rax + CTX_CUR_PROG], ebx
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glUseProgram

pfunc glDeleteProgram
    pret
pendfunc glDeleteProgram

pfunc glGetAttribLocation
    push rbx
    push r12
    mov ebx, edi
    mov r12, rsi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .neg
    test ebx, ebx
    jz .neg
    cmp ebx, FGL_MAX_PROGS
    jae .neg
    test r12, r12
    jz .neg
    imul rbx, rbx, SZ_FGL_PROG
    mov rdi, [rax + CTX_PROGS + rbx + PROG_VP]
    test rdi, rdi
    jz .neg
    mov rsi, r12
    call PLT.fsc_find_attr
    test rax, rax
    jz .neg
    movzx eax, word [rax + FSCV_SLOT]
    jmp .done
.neg:
    mov eax, -1
.done:
    pop r12
    pop rbx
    pret
pendfunc glGetAttribLocation

pfunc glGetUniformLocation
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                ; p
    mov r12, rsi                ; name
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .neg
    test r12, r12
    jz .neg
    test ebx, ebx
    jz .legacy
    cmp ebx, FGL_MAX_PROGS
    jae .legacy
    imul rcx, rbx, SZ_FGL_PROG
    lea r13, [rax + CTX_PROGS + rcx]
    cmp dword [r13 + PROG_USE_CUSTOM], 0
    je .legacy
    xor r14d, r14d
.cloop:
    cmp r14d, [r13 + PROG_N_UNIFS]
    jae .neg
    imul rax, r14, SZ_FGL_UNIF
    lea rdi, [r13 + PROG_UNIFS + rax + UNIF_NAME]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jnz .cnext
    lea eax, [r14 + 100]
    jmp .done
.cnext:
    inc r14d
    jmp .cloop
.legacy:
    mov rdi, r12
    lea rsi, [k_u_mvp]
    call PLT.strcmp
    test eax, eax
    mov eax, 1
    jz .done
    mov rdi, r12
    lea rsi, [k_u_model]
    call PLT.strcmp
    test eax, eax
    mov eax, 2
    jz .done
    mov rdi, r12
    lea rsi, [k_u_texw]
    call PLT.strcmp
    test eax, eax
    mov eax, 3
    jz .done
    mov rdi, r12
    lea rsi, [k_u_spec]
    call PLT.strcmp
    test eax, eax
    mov eax, 4
    jz .done
    mov rdi, r12
    lea rsi, [k_u_alpha]
    call PLT.strcmp
    test eax, eax
    mov eax, 5
    jz .done
    mov rdi, r12
    lea rsi, [k_u_light]
    call PLT.strcmp
    test eax, eax
    mov eax, 6
    jz .done
    mov rdi, r12
    lea rsi, [k_u_cam]
    call PLT.strcmp
    test eax, eax
    mov eax, 7
    jz .done
.neg:
    mov eax, -1
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetUniformLocation

include 'libgles2_prog_p5.inc'

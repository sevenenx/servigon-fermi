; =============================================================================
; libgles2_prog_p5.inc - _set_u & glUniform* / glUniformMatrix* (libGLESv2)
; =============================================================================

; static void _set_u(fgl_ctx_t *c, GLint loc, const float *v, int n)
plfunc _set_u
    push rbx
    push r12
    push r13
    push r14
    test rdi, rdi
    jz .done
    cmp esi, 100
    jl .done
    mov eax, [rdi + CTX_CUR_PROG]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_PROGS
    jae .done
    imul rax, rax, SZ_FGL_PROG
    lea rbx, [rdi + CTX_PROGS + rax] ; pr
    sub esi, 100
    cmp esi, [rbx + PROG_N_UNIFS]
    jae .done
    mov eax, esi
    imul rax, rax, SZ_FGL_UNIF
    lea r12, [rbx + PROG_UNIFS + rax] ; u
    cmp byte [r12 + UNIF_TYPE], FSC_TY_SAMP2D
    je .done
    mov r13, rdx                ; v
    mov r14d, ecx               ; n
    movsx eax, word [r12 + UNIF_VP_OFF]
    test eax, eax
    js .chk_fp
    sar eax, 2
    lea ecx, [eax + r14d]
    cmp ecx, 64
    jg .chk_fp
    lea rdi, [rbx + PROG_VP_CB0 + rax*4]
    mov rsi, r13
    movsxd rdx, r14d
    shl rdx, 2
    call PLT.memcpy
.chk_fp:
    movsx eax, word [r12 + UNIF_FP_OFF]
    test eax, eax
    js .done
    sar eax, 2
    lea ecx, [eax + r14d]
    cmp ecx, 64
    jg .done
    lea rdi, [rbx + PROG_FP_CB0 + rax*4]
    mov rsi, r13
    movsxd rdx, r14d
    shl rdx, 2
    call PLT.memcpy
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _set_u

pfunc glUniform1i
    push rbx
    sub rsp, 24
    mov ebx, edi
    cvtsi2ss xmm0, esi
    movss [rsp], xmm0
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 1
    call _set_u
    add rsp, 24
    pop rbx
    pret
pendfunc glUniform1i

pfunc glUniform1f
    push rbx
    sub rsp, 24
    mov ebx, edi
    movss [rsp], xmm0
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, 100
    jl .leg
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 1
    call _set_u
    jmp .done
.leg:
    mov ecx, [rsp]
    cmp ebx, 3
    jne .c4
    mov [rax + CTX_U_TEX_WEIGHT], ecx
    jmp .done
.c4:
    cmp ebx, 4
    jne .c5
    mov [rax + CTX_U_SPECULAR], ecx
    jmp .done
.c5:
    cmp ebx, 5
    jne .done
    mov [rax + CTX_U_ALPHA], ecx
.done:
    add rsp, 24
    pop rbx
    pret
pendfunc glUniform1f

pfunc glUniform2f
    push rbx
    sub rsp, 24
    mov ebx, edi
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 2
    call _set_u
    add rsp, 24
    pop rbx
    pret
pendfunc glUniform2f

pfunc glUniform3f
    push rbx
    sub rsp, 24
    mov ebx, edi
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, 100
    jl .leg
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 3
    call _set_u
    jmp .done
.leg:
    mov rcx, [rsp]
    mov edx, [rsp + 8]
    cmp ebx, 6
    jne .c7
    mov [rax + CTX_U_LIGHT], rcx
    mov [rax + CTX_U_LIGHT + 8], edx
    jmp .done
.c7:
    cmp ebx, 7
    jne .done
    mov [rax + CTX_U_CAM], rcx
    mov [rax + CTX_U_CAM + 8], edx
.done:
    add rsp, 24
    pop rbx
    pret
pendfunc glUniform3f

pfunc glUniform4f
    push rbx
    sub rsp, 24
    mov ebx, edi
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    movss [rsp + 12], xmm3
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 4
    call _set_u
    add rsp, 24
    pop rbx
    pret
pendfunc glUniform4f

include 'libgles2_prog_p6.inc'

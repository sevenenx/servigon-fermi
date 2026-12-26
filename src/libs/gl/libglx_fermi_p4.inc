; =============================================================================
; libglx_fermi_p4.inc - glXCreateContext, glXCreateNewContext, glXMakeCurrent
; =============================================================================

pfunc glXCreateContext
    push rbx
    push r12
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .have_sock
    lea rax, [k_def_sock]
.have_sock:
    mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .null
    mov r12, rax                ; gpu
    mov rdi, r12
    mov esi, 2
    call PLT.fermi_boost
    mov edi, 1
    mov esi, SZ_FGLX_CTX
    call PLT.calloc
    test rax, rax
    jnz .init_c
    mov rdi, r12
    call PLT.fermi_close
.null:
    xor eax, eax
    jmp .ret
.init_c:
    mov rbx, rax
    mov [rbx + CTX_GPU], r12
    mov dword [rbx + CTX_MAT_MODE], GL_MODELVIEW
    mov dword [rbx + CTX_FLAGS], 12
    mov dword [rbx + CTX_NEXT_LIST], 1
    lea rdi, [rbx + CTX_MV]
    call PLT.fglx_cm_ident
    lea rdi, [rbx + CTX_PROJ]
    call PLT.fglx_cm_ident
    mov dword [rbx + CTX_LIGHT0 + 8], 0x3F800000
    mov eax, 0x3F4CCCCD         ; 0.8f
    mov [rbx + CTX_MAT_COL + 0], eax
    mov [rbx + CTX_MAT_COL + 4], eax
    mov [rbx + CTX_MAT_COL + 8], eax
    mov [rbx + CTX_MAT_COL + 12], eax
    mov eax, 0x3F800000         ; 1.0f
    mov [rbx + CTX_CUR_COL + 0], eax
    mov [rbx + CTX_CUR_COL + 4], eax
    mov [rbx + CTX_CUR_COL + 8], eax
    mov [rbx + CTX_CUR_COL + 12], eax
    mov [rbx + CTX_CUR_NRM + 8], eax
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jnz .have_sd
    lea rax, [k_def_sdir]
.have_sd:
    lea rdi, [rbx + CTX_SDIR]
    mov esi, 256
    lea rdx, [k_fmt_s]
    mov rcx, rax
    xor eax, eax
    call PLT.snprintf
    mov rax, rbx
.ret:
    pop r12
    pop rbx
    pret
pendfunc glXCreateContext

pfunc glXCreateNewContext
    xor esi, esi
    mov rdx, rcx
    mov ecx, r8d
    call glXCreateContext
    pret
pendfunc glXCreateNewContext

pfunc glXMakeCurrent
    push rbx
    sub rsp, 8
    test rdx, rdx
    jnz .set
    mov qword [g_glx_cur], 0
    mov eax, 1
    jmp .ret
.set:
    mov rbx, rdx
    mov rdx, rsi                ; win = draw
    mov rsi, rdi                ; dpy
    mov rdi, rbx                ; c
    call _init_target
    test eax, eax
    jnz .fail
    mov [g_glx_cur], rbx
    mov eax, 1
    jmp .ret
.fail:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc glXMakeCurrent

include 'libglx_fermi_p5.inc'

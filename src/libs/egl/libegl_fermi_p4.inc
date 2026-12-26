; =============================================================================
; libegl_fermi_p4.inc - eglCreateContext & eglMakeCurrent for libEGL.so.1
; =============================================================================

pfunc eglCreateContext
    push rbx
    push r12
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .open
    lea rax, [k_def_sock]
.open:
    mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .fail
    mov rbx, rax
    mov rdi, rbx
    mov esi, 2
    call PLT.fermi_boost
    mov edi, 1
    mov esi, SZ_FGL_CTX
    call PLT.calloc
    test rax, rax
    jnz .init_c
    mov rdi, rbx
    call PLT.fermi_close
.fail:
    xor eax, eax
    jmp .done
.init_c:
    mov r12, rax
    mov [r12 + CTX_GPU], rbx
    mov dword [r12 + CTX_FLAGS], 12
    mov dword [r12 + CTX_NEXT_BUF], 1
    mov dword [r12 + CTX_NEXT_TEX], 1
    mov dword [r12 + CTX_NEXT_FBO], 1
    mov dword [r12 + CTX_NEXT_SHDR], 1
    mov dword [r12 + CTX_NEXT_PROG], 1
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jnz .fmt_sd
    lea rax, [k_def_sdir]
.fmt_sd:
    lea rdi, [r12 + CTX_SHADER_DIR]
    mov esi, 256
    lea rdx, [k_fmt_s]
    mov rcx, rax
    xor eax, eax
    call PLT.snprintf
    mov dword [r12 + CTX_U_LIGHT], 0x3EE66666     ; 0.45f
    mov dword [r12 + CTX_U_LIGHT + 4], 0x3F3851EC ; 0.72f
    mov dword [r12 + CTX_U_LIGHT + 8], 0x3F07AE14 ; 0.53f
    mov dword [r12 + CTX_U_CAM], 0x00000000       ; 0.0f
    mov dword [r12 + CTX_U_CAM + 4], 0x3FB33333   ; 1.4f
    mov dword [r12 + CTX_U_CAM + 8], 0x40733333   ; 3.8f
    mov dword [r12 + CTX_U_AMBIENT], 0x3E3851EC   ; 0.18f
    mov dword [r12 + CTX_U_DIFFUSE], 0x3F51EB85   ; 0.82f
    mov dword [r12 + CTX_U_SPECULAR], 0x3F59999A  ; 0.85f
    mov dword [r12 + CTX_U_ALPHA], 0x3F800000     ; 1.0f
    mov eax, 0x3F800000
    mov [r12 + CTX_U_MVP], eax
    mov [r12 + CTX_U_MVP + 20], eax
    mov [r12 + CTX_U_MVP + 40], eax
    mov [r12 + CTX_U_MVP + 60], eax
    mov [r12 + CTX_U_MODEL], eax
    mov [r12 + CTX_U_MODEL + 20], eax
    mov [r12 + CTX_U_MODEL + 40], eax
    mov [r12 + CTX_U_MODEL + 60], eax
    mov rax, r12
.done:
    pop r12
    pop rbx
    pret
pendfunc eglCreateContext

pfunc eglMakeCurrent
    push rbx
    push r12
    sub rsp, 16                 ; [rsp]=7th arg (16B aligned)
    mov r12, rsi                ; s (draw)
    mov rbx, rcx                ; c (ctx)
    test rbx, rbx
    jz .bind
    test r12, r12
    jz .bind
    mov eax, [r12 + SURF_W]
    cmp [rbx + CTX_WIDTH], eax
    jne .reinit
    mov eax, [r12 + SURF_H]
    cmp [rbx + CTX_HEIGHT], eax
    je .bind
.reinit:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, [r12 + SURF_W]
    mov ecx, [r12 + SURF_H]
    lea r8, [rbx + CTX_SHADER_DIR]
    call PLT.fermi_3d_init
    test eax, eax
    jnz .fail
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, 32
    mov ecx, 32
    lea r8, [k_egl_white32]
    mov r9d, 1
    lea rax, [rbx + CTX_DEFAULT_TEX]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    mov eax, [r12 + SURF_W]
    mov ecx, [r12 + SURF_H]
    mov [rbx + CTX_WIDTH], eax
    mov [rbx + CTX_HEIGHT], ecx
    mov rdi, [rbx + CTX_READ_CACHE]
    call PLT.free
    mov eax, [r12 + SURF_W]
    mov ecx, [r12 + SURF_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    mov [rbx + CTX_READ_CACHE], rax
.bind:
    mov [g_fgl_cur], rbx
    mov [g_fgl_surf], r12
    mov eax, EGL_TRUE
    jmp .done
.fail:
    xor eax, eax
.done:
    add rsp, 16
    pop r12
    pop rbx
    pret
pendfunc eglMakeCurrent

include 'libegl_fermi_p4b.inc'
include 'libegl_fermi_p5.inc'

; =============================================================================
; libegl_fermi_p2b.inc - Configs, API, Queries & ProcAddress for libEGL.so.1
; =============================================================================

pfunc eglGetConfigs
    test rsi, rsi
    jz .cnt
    cmp edx, 1
    jl .cnt
    mov rax, 0xF3100002
    mov [rsi], rax
.cnt:
    test rcx, rcx
    jz .ok
    mov dword [rcx], 1
.ok:
    mov eax, EGL_TRUE
    pret
pendfunc eglGetConfigs

pfunc eglChooseConfig
    mov rsi, rdx
    mov edx, ecx
    mov rcx, r8
    call eglGetConfigs
    pret
pendfunc eglChooseConfig

pfunc eglGetConfigAttrib
    test rcx, rcx
    jz .false
    cmp edx, EGL_RED_SIZE
    je .c8
    cmp edx, EGL_GREEN_SIZE
    je .c8
    cmp edx, EGL_BLUE_SIZE
    je .c8
    cmp edx, EGL_ALPHA_SIZE
    je .c8
    cmp edx, EGL_DEPTH_SIZE
    je .c24
    cmp edx, EGL_NATIVE_VISUAL_ID
    je .c0
    mov dword [rcx], 1
    jmp .ok
.c8:
    mov dword [rcx], 8
    jmp .ok
.c24:
    mov dword [rcx], 24
    jmp .ok
.c0:
    mov dword [rcx], 0
.ok:
    mov eax, EGL_TRUE
    pret
.false:
    xor eax, eax
    pret
pendfunc eglGetConfigAttrib

pfunc eglBindAPI
    mov eax, EGL_TRUE
    pret
pendfunc eglBindAPI

pfunc eglGetError
    mov eax, EGL_SUCCESS
    pret
pendfunc eglGetError

pfunc eglQueryString
    lea rax, [k_egl_vendor]
    cmp esi, EGL_VENDOR
    je .r
    lea rax, [k_egl_version]
    cmp esi, EGL_VERSION
    je .r
    lea rax, [k_egl_apis]
    cmp esi, EGL_CLIENT_APIS
    je .r
    lea rax, [k_egl_exts]
    cmp esi, EGL_EXTENSIONS
    je .r
    lea rax, [k_empty]
.r:
    pret
pendfunc eglQueryString

pfunc eglGetProcAddress
    mov rsi, rdi
    xor edi, edi
    call PLT.dlsym
    pret
pendfunc eglGetProcAddress

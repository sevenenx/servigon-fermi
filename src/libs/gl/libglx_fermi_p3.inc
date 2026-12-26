; =============================================================================
; libglx_fermi_p3.inc - fglx_flush_frame & Public GLX 1.4 Entry Points
; =============================================================================

pfunc fglx_flush_frame
    push rbx
    sub rsp, 24
    test rdi, rdi
    jz .zero
    cmp dword [rdi + CTX_DIRTY], 0
    je .zero
    cmp dword [rdi + CTX_ST3D_RDY], 0
    je .zero
    mov rbx, rdi
    cmp qword [rbx + CTX_CORE], 0
    je .ffp
    cmp dword [rbx + CTX_N_DRAWS], 0
    jne .ffp
    mov esi, 1
    call PLT.fgl_core_flush
    jmp .ret
.ffp:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    lea rdx, [rbx + CTX_DRAWS]
    mov ecx, [rbx + CTX_N_DRAWS]
    lea r8, [rbx + CTX_CLEAR_COL]
    mov r9d, [rbx + CTX_CLEAR_MASK]
    mov qword [rsp], 1
    mov qword [rsp + 8], 0
    call PLT.fermi_3d_render_custom
    mov dword [rbx + CTX_N_DRAWS], 0
    mov qword [rbx + CTX_IMM_POS], 0
    mov dword [rbx + CTX_CLEAR_MASK], 0
    mov dword [rbx + CTX_DIRTY], 0
    jmp .ret
.zero:
    xor eax, eax
.ret:
    add rsp, 24
    pop rbx
    pret
pendfunc fglx_flush_frame

pfunc glXQueryVersion
    test rsi, rsi
    jz .m
    mov dword [rsi], 1
.m: test rdx, rdx
    jz .r
    mov dword [rdx], 4
.r: mov eax, 1
    pret
pendfunc glXQueryVersion

pfunc glXQueryExtension
    test rsi, rsi
    jz .e
    mov dword [rsi], 0
.e: test rdx, rdx
    jz .r
    mov dword [rdx], 0
.r: mov eax, 1
    pret
pendfunc glXQueryExtension

pfunc glXIsDirect
    mov eax, 1
    pret
pendfunc glXIsDirect

pfunc glXQueryExtensionsString
    lea rax, [k_glx_exts]
    pret
pendfunc glXQueryExtensionsString

pfunc glXGetClientString
    cmp esi, GLX_VENDOR
    je .v
    cmp esi, GLX_VERSION
    je .ver
    lea rax, [k_empty]
    pret
.v: lea rax, [k_glx_vend]
    pret
.ver:
    lea rax, [k_glx_ver]
    pret
pendfunc glXGetClientString

pfunc glXWaitGL
    mov rdi, [g_glx_cur]
    call fglx_flush_frame
    pret
pendfunc glXWaitGL

pfunc glXWaitX
    pret
pendfunc glXWaitX

pfunc glXGetProcAddress
    mov rsi, rdi
    xor edi, edi
    call PLT.dlsym
    pret
pendfunc glXGetProcAddress

pfunc glXGetProcAddressARB
    call glXGetProcAddress
    pret
pendfunc glXGetProcAddressARB

pfunc glXChooseVisual
    push rbx
    push r12
    sub rsp, 80                 ; [rsp+0..63]=XVisualInfo tmpl, [rsp+64]=int n
    mov rbx, rdi
    mov r12d, esi
    mov rdi, rsp
    xor esi, esi
    mov edx, SZ_XVISINFO
    call PLT.memset
    mov [rsp + XVIS_SCR], r12d
    mov rdi, rbx
    mov esi, r12d
    call PLT.XDefaultVisual
    mov rdi, rax
    call PLT.XVisualIDFromVisual
    mov [rsp + XVIS_ID], rax
    mov dword [rsp + 64], 0
    mov rdi, rbx
    mov esi, VISUAL_BOTH_MASK
    mov rdx, rsp
    lea rcx, [rsp + 64]
    call PLT.XGetVisualInfo
    add rsp, 80
    pop r12
    pop rbx
    pret
pendfunc glXChooseVisual

pfunc glXChooseFBConfig
    push rbx
    sub rsp, 8
    mov rbx, rcx
    mov edi, 1
    mov esi, 8
    call PLT.calloc
    test rax, rax
    jz .z
    mov ecx, 0xF3200001
    mov [rax], rcx
    test rbx, rbx
    jz .r
    mov dword [rbx], 1
    jmp .r
.z: test rbx, rbx
    jz .r
    mov dword [rbx], 0
.r: add rsp, 8
    pop rbx
    pret
pendfunc glXChooseFBConfig

pfunc glXGetVisualFromFBConfig
    push rbx
    sub rsp, 8
    mov rbx, rdi
    call PLT.XDefaultScreen
    mov rdi, rbx
    mov esi, eax
    xor edx, edx
    call glXChooseVisual
    add rsp, 8
    pop rbx
    pret
pendfunc glXGetVisualFromFBConfig

include 'libglx_fermi_p4.inc'

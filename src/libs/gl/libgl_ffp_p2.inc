; =============================================================================
; libgl_ffp_p2.inc - State Queries, Viewport, Clear & Flush/Finish
; =============================================================================

pfunc glGetString
    cmp edi, GL_VENDOR
    je .vend
    cmp edi, GL_RENDERER
    je .rend
    cmp edi, GL_VERSION
    je .ver
    cmp edi, GL_SHADING_LANGUAGE_VER
    je .slv
    cmp edi, GL_EXTENSIONS
    je .exts
    lea rax, [k_gl_empty]
    pret
.vend: lea rax, [k_gl_vendor]
    pret
.rend: lea rax, [k_gl_renderer]
    pret
.ver: lea rax, [k_gl_version]
    pret
.slv: lea rax, [k_gl_slver]
    pret
.exts: lea rax, [k_gl_exts]
    pret
pendfunc glGetString

pfunc glGetError
    xor eax, eax
    pret
pendfunc glGetError

pfunc glViewport
    push rbx
    push r12
    mov ebx, edx
    mov r12d, ecx
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    jle .r
    test r12d, r12d
    jle .r
    mov [rax + CR_VPW], ebx
    mov [rax + CR_VPH], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glViewport

pfunc glScissor
    pret
pendfunc glScissor

pfunc glClearDepth
    pret
pendfunc glClearDepth

pfunc glDepthFunc
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_DFNC], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDepthFunc

pfunc glCullFace
    pret
pendfunc glCullFace

pfunc glFrontFace
    pret
pendfunc glFrontFace

pfunc glShadeModel
    pret
pendfunc glShadeModel

pfunc glBlendFunc
    pret
pendfunc glBlendFunc

pfunc glFlush
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fglx_flush_frame
    pret
pendfunc glFlush

pfunc glFinish
    push rbx
    sub rsp, 8
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    mov rdi, rbx
    call PLT.fglx_flush_frame
    mov rdi, [rbx + CTX_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
.r: add rsp, 8
    pop rbx
    pret
pendfunc glFinish

pfunc glClearColor
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    movss [rsp + 12], xmm3
    call PLT.fglx_cur
    test rax, rax
    jz .r
    movups xmm0, [rsp]
    movups [rax + CTX_CLEAR_COL], xmm0
.r: add rsp, 16
    pret
pendfunc glClearColor

pfunc glClear
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov dword [rax + CTX_N_DRAWS], 0
    mov qword [rax + CTX_IMM_POS], 0
    mov rcx, [rax + CTX_CORE]
    test rcx, rcx
    jz .msk
    mov dword [rcx + CR_N_ADV], 0
.msk:
    xor edx, edx
    test ebx, GL_COLOR_BUFFER_BIT
    jz .nd
    or edx, 0x3C
.nd: test ebx, GL_DEPTH_BUFFER_BIT
    jz .ns
    or edx, 0x01
.ns: test ebx, GL_STENCIL_BUFFER_BIT
    jz .st
    or edx, 0x02
.st: mov [rax + CTX_CLEAR_MASK], edx
    mov dword [rax + CTX_DIRTY], 1
.r: add rsp, 8
    pop rbx
    pret
pendfunc glClear

include 'libgl_ffp_p2b.inc'

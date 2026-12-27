; =============================================================================
; libgles2_fermi.asm - 100% Pure FASM2 Drop-in libGLESv2.so.2 Core State & Draw
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gles2_defs.inc'

extrn malloc
extrn free
extrn memcpy
extrn fgl_get_current_ctx
extrn fgl_flush_frame
extrn fgl_sync_fbo_to_tex
extrn fgl_submit_custom_draw
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_sync
extrn fermi_3d_init
extrn fermi_3d_upload_tex
extrn fermi_3d_read_rgba

section '.rodata' align 8
plobj k_gl_vendor
    db 'Fermi-Servigon', 0
pendobj k_gl_vendor
plobj k_gl_renderer
    db 'NVIDIA GF108M (NVS 5400M, 0x9197 v5.1)', 0
pendobj k_gl_renderer
plobj k_gl_version
    db 'OpenGL ES 3.0 Fermi-Servigon 5.1', 0
pendobj k_gl_version
plobj k_gl_glsl
    db 'OpenGL ES GLSL ES 3.00', 0
pendobj k_gl_glsl
plobj k_gl_exts
    db 'GL_OES_EGL_image GL_OES_EGL_image_external GL_OES_depth24 '
    db 'GL_OES_element_index_uint GL_EXT_texture_format_BGRA8888 '
    db 'GL_OES_texture_float GL_EXT_color_buffer_float', 0
pendobj k_gl_exts
plobj k_gl_empty
    db 0
pendobj k_gl_empty

section '.text' executable align 16

pfunc glGetString
    lea rax, [k_gl_vendor]
    cmp edi, GL_VENDOR
    je .r
    lea rax, [k_gl_renderer]
    cmp edi, GL_RENDERER
    je .r
    lea rax, [k_gl_version]
    cmp edi, GL_VERSION
    je .r
    lea rax, [k_gl_glsl]
    cmp edi, GL_SHADING_LANGUAGE_VERSION
    je .r
    lea rax, [k_gl_exts]
    cmp edi, GL_EXTENSIONS
    je .r
    lea rax, [k_gl_empty]
.r:
    pret
pendfunc glGetString

pfunc glGetError
    xor eax, eax
    pret
pendfunc glGetError

pfunc glViewport
    pret
pendfunc glViewport

pfunc glScissor
    pret
pendfunc glScissor

pfunc glClearDepthf
    pret
pendfunc glClearDepthf

pfunc glDepthFunc
    pret
pendfunc glDepthFunc

pfunc glCullFace
    pret
pendfunc glCullFace

pfunc glFrontFace
    pret
pendfunc glFrontFace

pfunc glBlendFunc
    pret
pendfunc glBlendFunc

pfunc glFlush
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    call PLT.fgl_flush_frame
    pret
pendfunc glFlush

pfunc glFinish
    push rbx
    sub rsp, 8
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rbx, rax
    mov rdi, rbx
    call PLT.fgl_flush_frame
    mov rdi, [rbx + CTX_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glFinish

pfunc glClearColor
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    movss [rsp + 12], xmm3
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rcx, [rsp]
    mov [rax + CTX_CLEAR_COL], rcx
    mov rcx, [rsp + 8]
    mov [rax + CTX_CLEAR_COL + 8], rcx
.done:
    add rsp, 16
    pret
pendfunc glClearColor

pfunc glClear
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov dword [rax + CTX_N_QUEUE], 0
    mov dword [rax + CTX_N_CDRAWS], 0
    mov qword [rax + CTX_SCRATCH_VBO_POS], 0
    mov qword [rax + CTX_SCRATCH_IBO_POS], 0
    xor ecx, ecx
    test ebx, GL_COLOR_BUFFER_BIT
    jz .chk_d
    or ecx, 0x3C
.chk_d:
    test ebx, GL_DEPTH_BUFFER_BIT
    jz .st
    or ecx, 0x01
.st:
    mov [rax + CTX_CLEAR_MASK], ecx
    mov dword [rax + CTX_DIRTY], 1
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glClear

include 'libgles2_fermi_p2.inc'
include 'libgles2_fermi_p3.inc'
include 'libgles2_fermi_p4.inc'
include 'libgles2_webgl2.inc'
pic_noexec_stack

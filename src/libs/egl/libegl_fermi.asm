; =============================================================================
; libegl_fermi.asm - 100% Pure FASM2 Drop-in libEGL.so.1 (X11/Wayland/GBM)
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gles2/gles2_defs.inc'
include 'egl_defs.inc'

extrn calloc
extrn malloc
extrn free
extrn getenv
extrn snprintf
extrn dlsym
extrn shmget
extrn shmat
extrn shmctl
extrn shmdt
extrn wl_display_interface
extrn XGetWindowAttributes
extrn XCreateGC
extrn XFreeGC
extrn XFlush
extrn XShmQueryExtension
extrn XShmCreateImage
extrn XShmAttach
extrn XShmDetach
extrn XShmPutImage
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_3d_init
extrn fermi_3d_upload_tex
extrn fermi_3d_render
extrn fermi_3d_render_custom
extrn fermi_3d_read_rgba
extrn fermi_prime_init
extrn fermi_prime_present_xrgb
extrn fermi_prime_fini
extrn fegl_swap_gbm_surface

section '.bss' writeable align 8
plobj g_fgl_cur
    rq 1
pendobj g_fgl_cur
plobj g_fgl_surf
    rq 1
pendobj g_fgl_surf

section '.rodata' align 8
plobj k_egl_white32
    db 4096 dup 0xFF
pendobj k_egl_white32
plobj k_egl_vendor
    db 'Fermi-Servigon', 0
pendobj k_egl_vendor
plobj k_egl_version
    db '1.5 Fermi-Servigon GF108M v5.1', 0
pendobj k_egl_version
plobj k_egl_apis
    db 'OpenGL_ES OpenGL', 0
pendobj k_egl_apis
plobj k_egl_exts
    db 'EGL_KHR_platform_gbm EGL_MESA_platform_gbm EGL_KHR_platform_wayland '
    db 'EGL_EXT_platform_wayland EGL_KHR_image_base EGL_EXT_image_dma_buf_import '
    db 'EGL_EXT_image_dma_buf_import_modifiers EGL_KHR_create_context '
    db 'EGL_KHR_surfaceless_context', 0
pendobj k_egl_exts
plobj k_empty
    db 0
pendobj k_empty
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_env_sdir
    db 'FERMI_SHADER_DIR', 0
pendobj k_env_sdir
plobj k_def_sdir
    db FERMI_DEFAULT_DIST_DIR, 0
pendobj k_def_sdir
plobj k_fmt_s
    db '%s', 0
pendobj k_fmt_s

section '.text' executable align 16

pfunc fgl_get_current_ctx
    mov rax, [g_fgl_cur]
    pret
pendfunc fgl_get_current_ctx

pfunc fgl_set_current_ctx
    mov [g_fgl_cur], rdi
    pret
pendfunc fgl_set_current_ctx

pfunc fgl_flush_frame
    push rbx
    push r12
    push r13
    sub rsp, 40                 ; 3 pushes + 40 = 64 (16B aligned)
    xor r13d, r13d
    test rdi, rdi
    jz .done
    cmp dword [rdi + CTX_DIRTY], 0
    je .done
    mov rbx, rdi
    lea r12, [rbx + CTX_ST3D]
    mov eax, [rbx + CTX_BOUND_FBO]
    test eax, eax
    jz .st_ok
    imul rax, rax, SZ_FGL_FBO
    lea rdx, [rbx + CTX_FBOS + rax]
    cmp dword [rdx + FBO_READY], 0
    je .st_ok
    lea r12, [rdx + FBO_ST3D]
.st_ok:
    cmp dword [rbx + CTX_N_CDRAWS], 0
    jne .custom
    cmp dword [rbx + CTX_N_QUEUE], 0
    jne .legacy
    cmp dword [rbx + CTX_CLEAR_MASK], 0
    je .reset
.custom:
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r12
    lea rdx, [rbx + CTX_CDRAWS]
    mov ecx, [rbx + CTX_N_CDRAWS]
    lea r8, [rbx + CTX_CLEAR_COL]
    mov r9d, [rbx + CTX_CLEAR_MASK]
    mov qword [rsp], 1
    mov qword [rsp + 8], 0
    call PLT.fermi_3d_render_custom
    mov r13d, eax
    jmp .reset
.legacy:
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r12
    lea rdx, [rbx + CTX_QUEUE]
    mov ecx, [rbx + CTX_N_QUEUE]
    lea r8, [rbx + CTX_U_LIGHT]
    lea r9, [rbx + CTX_U_CAM]
    lea rax, [rbx + CTX_CLEAR_COL]
    mov [rsp], rax
    mov qword [rsp + 8], 1
    mov qword [rsp + 16], 0
    call PLT.fermi_3d_render
    mov r13d, eax
.reset:
    mov dword [rbx + CTX_N_QUEUE], 0
    mov dword [rbx + CTX_N_CDRAWS], 0
    mov qword [rbx + CTX_SCRATCH_VBO_POS], 0
    mov qword [rbx + CTX_SCRATCH_IBO_POS], 0
    mov dword [rbx + CTX_CLEAR_MASK], 0
    mov dword [rbx + CTX_DIRTY], 0
    mov eax, [rbx + CTX_BOUND_FBO]
    test eax, eax
    jz .done
    imul rax, rax, SZ_FGL_FBO
    mov dword [rbx + CTX_FBOS + rax + FBO_DIRTY], 1
.done:
    mov eax, r13d
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_flush_frame

include 'libegl_fermi_p2.inc'
include 'libegl_fermi_p3.inc'
include 'libegl_fermi_p4.inc'
pic_noexec_stack

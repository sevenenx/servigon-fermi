; =============================================================================
; libglx_fermi.asm - 100% Pure FASM2 GLX 1.4 + FFP sm_21 JIT + X11 XShm Present
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn calloc
extrn malloc
extrn free
extrn memset
extrn getenv
extrn snprintf
extrn dlsym
extrn shmget
extrn shmat
extrn shmdt
extrn shmctl
extrn XGetWindowAttributes
extrn XCreateGC
extrn XFreeGC
extrn XDefaultScreen
extrn XDefaultVisual
extrn XDefaultDepth
extrn XDestroyImage
extrn XVisualIDFromVisual
extrn XGetVisualInfo
extrn XSetErrorHandler
extrn XSync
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
extrn fermi_3d_render_custom
extrn fermi_load_code
extrn fermi_prime_init
extrn fermi_prime_fini
extrn fermi_prime_present_xrgb
extrn fermi_prime_present_tiled_xrgb
extrn fermi_adv_detile_rt
extrn fsc_compile_glsl
extrn fgl_core_flush
extrn fgl_core_destroy
extrn fglx_cm_ident

section '.bss' writeable align 8
plobj g_glx_cur
    rq 1
pendobj g_glx_cur
plobj g_xshm_err
    rd 1
    rd 1
pendobj g_xshm_err

section '.rodata' align 8
plobj k_glx_white32
    db 4096 dup 0xFF
pendobj k_glx_white32
plobj k_ffp_vs
    db 'attribute vec4 a_pos;', 10
    db 'attribute vec4 a_nrm;', 10
    db 'attribute vec4 a_col;', 10
    db 'uniform mat4 u_mvp;', 10
    db 'uniform mat4 u_mv;', 10
    db 'varying vec3 v_nrm;', 10
    db 'varying vec4 v_col;', 10
    db 'void main() {', 10
    db '    v_nrm = normalize((u_mv * vec4(a_nrm.xyz, 0.0)).xyz);', 10
    db '    v_col = a_col;', 10
    db '    gl_Position = u_mvp * a_pos;', 10
    db '}', 10, 0
pendobj k_ffp_vs

plobj k_ffp_fs
    db 'varying vec3 v_nrm;', 10
    db 'varying vec4 v_col;', 10
    db 'uniform vec4 u_light;', 10
    db 'uniform vec4 u_mat;', 10
    db 'uniform float u_lit;', 10
    db 'void main() {', 10
    db '    vec3 N = normalize(v_nrm);', 10
    db '    vec3 L = normalize(u_light.xyz);', 10
    db '    float d = max(dot(N, L), 0.0);', 10
    db '    vec3 lit = u_mat.xyz * (0.22 + 0.78 * d);', 10
    db '    vec3 outc = mix(v_col.xyz, lit, u_lit);', 10
    db '    gl_FragColor = vec4(outc, 1.0);', 10
    db '}', 10, 0
pendobj k_ffp_fs

plobj k_glx_exts
    db 'GLX_ARB_get_proc_address GLX_ARB_create_context '
    db 'GLX_ARB_create_context_profile GLX_EXT_create_context_es2_profile', 0
pendobj k_glx_exts
plobj k_glx_vend
    db 'Fermi-Servigon', 0
pendobj k_glx_vend
plobj k_glx_ver
    db '1.4 Fermi-Servigon GF108M', 0
pendobj k_glx_ver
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

pfunc fglx_cur
    mov rax, [g_glx_cur]
    pret
pendfunc fglx_cur

plfunc _xshm_eh
    mov dword [g_xshm_err], 1
    xor eax, eax
    pret
pendfunc _xshm_eh

plfunc _xshm_free
    push rbx
    sub rsp, 8
    mov rbx, rdi
    cmp dword [rbx + CTX_USE_XSHM], 0
    je .chk_gc
    mov rdi, [rbx + CTX_DPY]
    test rdi, rdi
    jz .chk_gc
    lea rsi, [rbx + CTX_XSHM]
    call PLT.XShmDetach
    mov rdi, [rbx + CTX_XIMG]
    mov qword [rdi + XIMG_DATA], 0
    call PLT.XDestroyImage
    mov rdi, [rbx + CTX_XSHM + XSHM_ADDR]
    call PLT.shmdt
    mov dword [rbx + CTX_USE_XSHM], 0
    mov qword [rbx + CTX_XIMG], 0
.chk_gc:
    mov rsi, [rbx + CTX_XGC]
    test rsi, rsi
    jz .done
    mov rdi, [rbx + CTX_DPY]
    test rdi, rdi
    jz .done
    call PLT.XFreeGC
    mov qword [rbx + CTX_XGC], 0
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc _xshm_free

include 'libglx_fermi_p2.inc'
include 'libglx_fermi_p3.inc'
pic_noexec_stack

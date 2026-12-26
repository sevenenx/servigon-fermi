; =============================================================================
; libgl_ffp.asm - 100% Pure FASM2 OpenGL 1.x/2.1 Matrix Stack, State & ReadPx
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn memcpy
extrn sincosf
extrn fermi_sync
extrn fermi_3d_read_rgba
extrn fermi_adv_detile_rt
extrn fglx_cur
extrn fglx_flush_frame
extrn fgl_core_get

section '.rodata' align 8
plobj k_gl_vendor
    db 'Fermi-Servigon', 0
pendobj k_gl_vendor
plobj k_gl_renderer
    db 'NVIDIA GF108M (NVS 5400M, 0x9197 v4.0)', 0
pendobj k_gl_renderer
plobj k_gl_version
    db '4.5 (Core Profile) Fermi-Servigon 4.0', 0
pendobj k_gl_version
plobj k_gl_slver
    db '4.50', 0
pendobj k_gl_slver
plobj k_gl_exts
    db 'GL_ARB_vertex_array_object GL_ARB_uniform_buffer_object '
    db 'GL_ARB_framebuffer_object GL_ARB_draw_instanced '
    db 'GL_ARB_compute_shader GL_ARB_shader_storage_buffer_object '
    db 'GL_ARB_buffer_storage GL_ARB_texture_storage '
    db 'GL_ARB_texture_float GL_EXT_texture_compression_s3tc '
    db 'GL_ARB_texture_compression_rgtc GL_ARB_sync '
    db 'GL_ARB_timer_query GL_KHR_debug', 0
pendobj k_gl_exts
plobj k_gl_empty
    db 0
pendobj k_gl_empty
align 8
plobj k_d_two
    dq 0x4000000000000000       ; 2.0
pendobj k_d_two
plobj k_d_ntwo
    dq 0xC000000000000000       ; -2.0
pendobj k_d_ntwo
plobj k_d_sign
    dq 0x8000000000000000       ; -0.0
pendobj k_d_sign
plobj k_f_eps
    dd 0x358637BD               ; 1e-6f
pendobj k_f_eps
plobj k_f_deg2rad
    dd 0x3C8EFA35               ; (float)(M_PI / 180.0)
pendobj k_f_deg2rad
plobj k_f_one
    dd 0x3F800000               ; 1.0f
pendobj k_f_one

section '.text' executable align 16

pfunc fglx_cm_ident
    pxor xmm0, xmm0
    movups [rdi], xmm0
    movups [rdi + 16], xmm0
    movups [rdi + 32], xmm0
    movups [rdi + 48], xmm0
    mov eax, 0x3F800000
    mov [rdi], eax
    mov [rdi + 20], eax
    mov [rdi + 40], eax
    mov [rdi + 60], eax
    pret
pendfunc fglx_cm_ident

pfunc fglx_cm_mul
    movups xmm4, [rsi]
    movups xmm5, [rsi + 16]
    movups xmm6, [rsi + 32]
    movups xmm7, [rsi + 48]
    ; col 0
    movups xmm0, [rdx]
    movaps xmm8, xmm0
    shufps xmm8, xmm8, 0x00
    mulps xmm8, xmm4
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0x55
    mulps xmm1, xmm5
    addps xmm8, xmm1
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0xAA
    mulps xmm1, xmm6
    addps xmm8, xmm1
    shufps xmm0, xmm0, 0xFF
    mulps xmm0, xmm7
    addps xmm8, xmm0
    ; col 1
    movups xmm0, [rdx + 16]
    movaps xmm9, xmm0
    shufps xmm9, xmm9, 0x00
    mulps xmm9, xmm4
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0x55
    mulps xmm1, xmm5
    addps xmm9, xmm1
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0xAA
    mulps xmm1, xmm6
    addps xmm9, xmm1
    shufps xmm0, xmm0, 0xFF
    mulps xmm0, xmm7
    addps xmm9, xmm0
    ; col 2
    movups xmm0, [rdx + 32]
    movaps xmm10, xmm0
    shufps xmm10, xmm10, 0x00
    mulps xmm10, xmm4
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0x55
    mulps xmm1, xmm5
    addps xmm10, xmm1
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0xAA
    mulps xmm1, xmm6
    addps xmm10, xmm1
    shufps xmm0, xmm0, 0xFF
    mulps xmm0, xmm7
    addps xmm10, xmm0
    ; col 3
    movups xmm0, [rdx + 48]
    movaps xmm11, xmm0
    shufps xmm11, xmm11, 0x00
    mulps xmm11, xmm4
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0x55
    mulps xmm1, xmm5
    addps xmm11, xmm1
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0xAA
    mulps xmm1, xmm6
    addps xmm11, xmm1
    shufps xmm0, xmm0, 0xFF
    mulps xmm0, xmm7
    addps xmm11, xmm0
    movups [rdi], xmm8
    movups [rdi + 16], xmm9
    movups [rdi + 32], xmm10
    movups [rdi + 48], xmm11
    pret
pendfunc fglx_cm_mul

plfunc _cur_mat
    cmp dword [rdi + CTX_MAT_MODE], GL_PROJECTION
    je .proj
    mov eax, [rdi + CTX_MV_TOP]
    shl rax, 6
    lea rax, [rdi + CTX_MV + rax]
    pret
.proj:
    mov eax, [rdi + CTX_PROJ_TOP]
    shl rax, 6
    lea rax, [rdi + CTX_PROJ + rax]
    pret
pendfunc _cur_mat

include 'libgl_ffp_p2.inc'
include 'libgl_ffp_p3.inc'
include 'libgl_ffp_p4.inc'
pic_noexec_stack

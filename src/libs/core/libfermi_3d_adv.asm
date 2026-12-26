; =============================================================================
; libfermi_3d_adv.asm - 100% Pure FASM2 0x9197 MRT/MSAA4/Z24S8/UBO + 7-CB0 Ring
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

FSC_BIN_BYTES_OFF = 0x4050

extrn calloc
extrn free
extrn fermi_adv_tile_mode
extrn fermi_push_raw
extrn fermi_push_raw_async
extrn fermi_load_code
extrn fermi_alloc
extrn fermi_write
extrn fermi_tex_create_rt_view
extrn fsc_compile_glsl

section '.bss' writeable align 8
plobj g_rctx
    rq 1
pendobj g_rctx
plobj g_rv_va
    rq 1
pendobj g_rv_va
plobj g_ri_va
    rq 1
pendobj g_ri_va
plobj g_rt_va
    rq 1
pendobj g_rt_va
plobj g_rvp
    rd 1
pendobj g_rvp
plobj g_rfp
    rd 1
pendobj g_rfp
plobj g_rt_slot
    rd 1
pendobj g_rt_slot
plobj g_rt_w
    rd 1
pendobj g_rt_w
plobj g_rt_h
    rd 1
pendobj g_rt_h

section '.rodata' align 8
plobj k_half_f
    dd 0x3F000000
pendobj k_half_f
plobj k_nhalf_f
    dd 0xBF000000
pendobj k_nhalf_f
plobj k_res_vs
    db 'layout(location=0) in vec4 a_pos; layout(location=3) in vec4 a_uv; out vec2 v_uv; void main(){ gl_Position=a_pos; v_uv=a_uv.xy; }', 0
pendobj k_res_vs
plobj k_res_fs
    db 'uniform sampler2D u_ms; in vec2 v_uv; out vec4 c; void main(){ c = texture2D(u_ms, v_uv); }', 0
pendobj k_res_fs
align 4
plobj k_res_qv
    ; 4 vertices x 16 floats
    dd 0xBF800000, 0xBF800000, 0, 0x3F800000,  0, 0, 0x3F800000, 0,  0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000,  0, 0x3F800000, 0, 0
    dd 0x3F800000, 0xBF800000, 0, 0x3F800000,  0, 0, 0x3F800000, 0,  0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000,  0x3F800000, 0x3F800000, 0, 0
    dd 0x3F800000, 0x3F800000, 0, 0x3F800000,  0, 0, 0x3F800000, 0,  0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000,  0x3F800000, 0, 0, 0
    dd 0xBF800000, 0x3F800000, 0, 0x3F800000,  0, 0, 0x3F800000, 0,  0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000,  0, 0, 0, 0
pendobj k_res_qv
plobj k_res_qi
    dd 0, 1, 2, 0, 2, 3
pendobj k_res_qi

section '.text' executable align 16

macro pb_inc sc, m, cnt
    mov dword [r15], (1 shl 29) or (((cnt) and 0x1FFF) shl 16) or ((sc) shl 13) or ((m) shr 2)
    add r15, 4
end macro
macro pb_w val
    mov dword [r15], val
    add r15, 4
end macro
macro pb_m1 m, val
    pb_inc SUBCH_3D, m, 1
    pb_w val
end macro

; static uint32_t *emit_pass_setup(uint32_t *pb_cur, const fermi_adv_pass_t *p, int need_z)
plfunc emit_pass_setup
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=nrt, [4]=sw, [8]=sh, [12]=tm, [16]=need_z
    mov r15, rdi                ; pb_cur
    mov rbx, rsi                ; p
    mov [rsp + 16], edx         ; need_z
    mov eax, [rbx + OFF_AP_NRT]
    cmp eax, 1
    jb .nrt1
    cmp eax, 4
    jbe .nrt_ok
.nrt1: mov eax, 1
.nrt_ok:
    mov [rsp], eax              ; nrt
    mov ecx, [rbx + OFF_AP_W]
    mov edx, [rbx + OFF_AP_H]
    cmp dword [rbx + OFF_AP_MSAA], 0
    je .sz_ok
    shl ecx, 1
    shl edx, 1
.sz_ok:
    mov [rsp + 4], ecx          ; sw
    mov [rsp + 8], edx          ; sh
    mov eax, [rbx + OFF_AP_TM]
    test eax, eax
    jnz .tm_ok
    mov edi, edx
    call PLT.fermi_adv_tile_mode
.tm_ok:
    mov [rsp + 12], eax         ; tm
    pb_m1 0x0110, 0
    pb_inc SUBCH_3D, 0x0FF4, 2
    mov eax, [rbx + OFF_AP_W]
    shl eax, 16
    pb_w eax
    mov eax, [rbx + OFF_AP_H]
    shl eax, 16
    pb_w eax
    mov r12d, [rsp]             ; rt_ctl = nrt
    xor r13d, r13d              ; i = 0..nrt-1
.rt_l:
    cmp r13d, [rsp]
    jae .rt_done
    mov rax, [rbx + OFF_AP_RTVA + r13*8]
    test rax, rax
    jnz .va_ok
    mov eax, r13d
    shl rax, 22                 ; i * 0x400000
    add rax, FERMI_VA_TILED_RT
.va_ok:
    lea ecx, [r13*2 + r13 + 4]  ; 4 + i*3
    mov edx, r13d
    shl edx, cl
    or r12d, edx
    mov edx, r13d
    shl edx, 4                  ; (i * 0x40) >> 2
    add edx, (0x0800 shr 2)
    or edx, (1 shl 29) or (9 shl 16) or (SUBCH_3D shl 13)
    pb_w edx
    mov rcx, rax
    shr rcx, 32
    pb_w ecx
    pb_w eax
    mov ecx, [rsp + 4]
    pb_w ecx
    mov ecx, [rsp + 8]
    pb_w ecx
    mov ecx, [rbx + OFF_AP_RTFMT + r13*4]
    test ecx, ecx
    mov edx, FERMI_RT_FMT_RGBA8
    cmovz ecx, edx
    pb_w ecx
    mov ecx, [rsp + 12]
    pb_w ecx
    pb_w 1
    pb_w 0
    pb_w 0
    inc r13d
    jmp .rt_l

include 'libfermi_3d_adv_s2.inc'

; =============================================================================
; libfermi_3d_ext.asm - 100% Pure FASM2 Custom JIT Shader 0x9197 Draw Engine
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn fermi_push_raw
extrn fermi_push_raw_async

section '.rodata' align 4
plobj k_half_f
    dd 0x3F000000
pendobj k_half_f
plobj k_nhalf_f
    dd 0xBF000000
pendobj k_nhalf_f

section '.text' executable align 16

macro pb_inc sc, m, cnt
    mov dword [r15], (1 shl 29) or (((cnt) and 0x1FFF) shl 16) or ((sc) shl 13) or ((m) shr 2)
    add r15, 4
end macro
macro pb_noninc sc, m, cnt
    mov dword [r15], (3 shl 29) or (((cnt) and 0x1FFF) shl 16) or ((sc) shl 13) or ((m) shr 2)
    add r15, 4
end macro
macro pb_w val
    mov dword [r15], val
    add r15, 4
end macro

; int fermi_3d_render_custom(ctx, st, draws, count, clear4, clear_mask, [rbp+16]=detile, [24]=gpu_ns*)
pfunc fermi_3d_render_custom
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [0]=ctx, [8]=count, [16]=pb, [24]=last_vp, [28]=last_fp, [32]=last_tex, [36]=last_flg
    mov [rsp], rdi
    mov r12, rsi
    mov r13, rdx
    mov [rsp + 8], ecx
    mov dword [rsp + 24], -1
    mov dword [rsp + 28], -1
    mov dword [rsp + 32], -1
    mov dword [rsp + 36], -1
    lea r15, [rdi + OFF_FC_PB]
    mov [rsp + 16], r15
    mov eax, [r12 + OFF_3D_W]
    mov ecx, [r12 + OFF_3D_H]
    mov edx, eax
    shl edx, 16
    mov esi, ecx
    shl esi, 16
    pb_inc SUBCH_3D, 0x0FF4, 2
    pb_w edx
    pb_w esi
    pb_inc SUBCH_3D, 0x0800, 9
    mov rbx, [r12 + OFF_3D_RTBL]
    mov rdi, rbx
    shr rdi, 32
    pb_w edi
    pb_w ebx
    pb_w eax
    pb_w ecx
    pb_w 0xD5
    pb_w TILE_16GOB
    pb_w 1
    pb_w 0
    pb_w 0
    pb_inc SUBCH_3D, 0x0FE0, 5
    mov rbx, [r12 + OFF_3D_ZETA]
    mov rdi, rbx
    shr rdi, 32
    pb_w edi
    pb_w ebx
    pb_w 0x0A
    pb_w TILE_16GOB
    pb_w 0
    pb_inc SUBCH_3D, 0x1538, 1
    pb_w 1
    pb_inc SUBCH_3D, 0x1228, 3
    pb_w eax
    pb_w ecx
    pb_w 0x10001
    pb_inc SUBCH_3D, 0x179C, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x0A00, 6
    cvtsi2ss xmm0, eax
    mulss xmm0, [k_half_f]
    cvtsi2ss xmm1, ecx
    movss xmm2, xmm1
    mulss xmm2, [k_nhalf_f]
    mulss xmm1, [k_half_f]
    movd [r15], xmm0
    movd [r15 + 4], xmm2
    mov dword [r15 + 8], 0x3F000000
    movd [r15 + 12], xmm0
    movd [r15 + 16], xmm1
    mov dword [r15 + 20], 0x3F000000
    add r15, 24
    pb_inc SUBCH_3D, 0x0C00, 2
    pb_w edx
    pb_w esi
    ; v5.1 2D Dirty-Rect Scissor-Clear (when ctx->dirty_rect.w > 0 && h > 0)
    mov rdi, [rsp]
    mov eax, [rdi + OFF_FC_DRECT + 8]
    test eax, eax
    jz .full_scis
    mov ecx, [rdi + OFF_FC_DRECT + 12]
    test ecx, ecx
    jz .full_scis
    mov edx, [rdi + OFF_FC_DRECT + 0]
    add eax, edx
    shl eax, 16
    or edx, eax                 ; x | ((x+rw) << 16)
    mov esi, [rdi + OFF_FC_DRECT + 4]
    add ecx, esi
    shl ecx, 16
    or esi, ecx                 ; y | ((y+rh) << 16)
.full_scis:
    pb_inc SUBCH_3D, 0x0E00, 3
    pb_w 1
    pb_w edx
    pb_w esi
    test r9d, r9d               ; clear_mask
    jz .no_clr
    pb_inc SUBCH_3D, 0x0D80, 4
    mov eax, [r8]
    pb_w eax
    mov eax, [r8 + 4]
    pb_w eax
    mov eax, [r8 + 8]
    pb_w eax
    mov eax, [r8 + 12]
    pb_w eax
    pb_inc SUBCH_3D, 0x0D90, 1
    pb_w 0x3F800000
    pb_inc SUBCH_3D, 0x19D0, 1
    pb_w r9d
.no_clr:
    pb_inc SUBCH_3D, 0x1608, 2
    pb_w 0
    pb_w 0x20100000
    pb_inc SUBCH_3D, 0x021C, 1
    pb_w 0x1111
    pb_inc SUBCH_3D, 0x1160, 4
    pb_w 0x38200000
    pb_w 0x38200800
    pb_w 0x38201000
    pb_w 0x38201800
    pb_inc SUBCH_3D, 0x130C, 1
    pb_w 0x201
    xor r14d, r14d              ; i = 0

include 'libfermi_3d_ext_s2.inc'
include 'libfermi_3d_ext_s3.inc'

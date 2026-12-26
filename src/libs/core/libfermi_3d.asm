; =============================================================================
; libfermi_3d.asm - 100% Pure FASM2 0x9197 Block-Linear Z32+TEX+Blinn-Phong
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn snprintf
extrn fermi_alloc
extrn fermi_write
extrn fermi_read
extrn fermi_load_kernel_file
extrn fermi_push_raw
extrn fermi_push_raw_async
extrn fermi_pb_m2mf_inline

section '.rodata' align 8
plobj k_fmt_vp
    db '%s/vp_pbr3d_sm21.bin', 0
pendobj k_fmt_vp
plobj k_fmt_fp
    db '%s/fp_phong_tex_sm21.bin', 0
pendobj k_fmt_fp
align 4
plobj k_half_f
    dd 0x3F000000               ; 0.5f
pendobj k_half_f
plobj k_nhalf_f
    dd 0xBF000000               ; -0.5f
pendobj k_nhalf_f

section '.text' executable align 16

; Shared pushbuffer helper: emit_m1(pb_ptr_reg, method, val) -> macro for clean zero-overhead!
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

pfunc fermi_3d_init
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 520                ; [rsp]=path[512]
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; st
    mov r13d, edx               ; w
    mov r14d, ecx               ; h
    mov r15, r8                 ; shader_dir
    mov rdi, r12
    xor eax, eax
    mov ecx, SZ_F3DST / 8
    rep stosq
    mov [r12 + OFF_3D_W], r13d
    mov [r12 + OFF_3D_H], r14d
    lea eax, [r13*4]
    mov [r12 + OFF_3D_P], eax
    imul rax, r14
    mov rdi, rbx
    mov rsi, rax
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .om
    mov [r12 + OFF_3D_FB], rax
    mov qword [r12 + OFF_3D_RTBL], FERMI_VA_TILED_RT
    mov qword [r12 + OFF_3D_ZETA], FERMI_VA_TILED_Z
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_vp]
    mov rcx, r15
    xor eax, eax
    call PLT.snprintf
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [r12 + OFF_3D_VP]
    call PLT.fermi_load_kernel_file
    test eax, eax
    jnz .ret
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_fp]
    mov rcx, r15
    xor eax, eax
    call PLT.snprintf
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [r12 + OFF_3D_FP]
    call PLT.fermi_load_kernel_file
    jmp .ret
.om: mov eax, -ENOMEM
.ret:
    add rsp, 520
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_3d_init

; int fermi_3d_upload_tex(ctx, st, w, h, rgba, linear, slot_out)

include 'libfermi_3d_s2.inc'
include 'libfermi_3d_s3.inc'
include 'libfermi_3d_s4.inc'
include 'libfermi_3d_s5.inc'

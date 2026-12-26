; fermi_viewer_scene2.inc - fv_build_objs

; static void fv_build_objs(o[3], ms[3], tex, VP, float t)
; Locals (5 callee=40B, sub rsp, 344 -> 384B aligned):
;  [rsp+0..63]=M0, [rsp+64..127]=M1, [rsp+128..191]=M2,
;  [rsp+192..255]=T, [rsp+256..319]=R, [rsp+320]=t, [rsp+324]=x1, [rsp+328]=y1
plfunc fv_build_objs
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 344
    mov rbx, rdi                ; o
    mov r12, rsi                ; ms
    mov r13d, edx               ; tex
    mov r14, rcx                ; VP
    movss [rsp + 320], xmm0     ; t
    mov rdi, rbx
    xor esi, esi
    mov edx, SZ_FERMI_3D_OBJ * 3
    call PLT.memset
    ; Object 0: torus
    lea rdi, [rsp + 192]        ; T
    movss xmm0, [k_f32_n018]
    movss xmm1, [k_f32_012]
    xorps xmm2, xmm2
    call fm_translate
    lea rdi, [rsp + 256]        ; R
    movss xmm0, [rsp + 320]
    mulss xmm0, [k_f32_070]
    addss xmm0, [k_f32_055]
    movss xmm1, [rsp + 320]
    mulss xmm1, [k_f32_110]
    call fm_rot_xy
    mov rdi, rsp                ; M0
    lea rsi, [rsp + 192]
    lea rdx, [rsp + 256]
    call fm_mul
    mov rdi, rbx
    mov rsi, r12
    mov edx, SZ_FERMI_MESH
    call PLT.memcpy
    lea rdi, [rbx + FO_MVP]
    mov rsi, r14
    mov rdx, rsp
    call fm_mul
    lea rdi, [rbx + FO_MODEL]
    mov rsi, rsp
    mov edx, 64
    call PLT.memcpy
    mov dword [rbx + FO_AMB], 0x3E23D70A    ; 0.16
    mov dword [rbx + FO_DIF], 0x3F570A3D    ; 0.84
    mov dword [rbx + FO_SPEC], 0x3F666666   ; 0.90
    mov dword [rbx + FO_TEXW], 0x3E4CCCCD   ; 0.20
    mov dword [rbx + FO_ALPHA], 0x3F800000  ; 1.0
    mov [rbx + FO_TEXSLOT], r13d
    mov dword [rbx + FO_FLAGS], 13
    ; Object 1: ruby sphere
    movss xmm0, [rsp + 320]
    mulss xmm0, [k_f32_090]
    call PLT.cosf
    mulss xmm0, [k_f32_065]
    movss [rsp + 324], xmm0     ; x1
    movss xmm0, [rsp + 320]
    mulss xmm0, [k_f32_130]
    call PLT.sinf
    mulss xmm0, [k_f32_018]
    addss xmm0, [k_f32_n005]
    movss [rsp + 328], xmm0     ; y1
    movss xmm0, [rsp + 320]
    mulss xmm0, [k_f32_090]
    call PLT.sinf
    mulss xmm0, [k_f32_035]     ; z1 in xmm0
    movaps xmm2, xmm0
    movss xmm0, [rsp + 324]
    movss xmm1, [rsp + 328]
    lea rdi, [rsp + 64]         ; M1
    call fm_translate
    lea r15, [rbx + SZ_FERMI_3D_OBJ]
    mov rdi, r15
    lea rsi, [r12 + SZ_FERMI_MESH]
    mov edx, SZ_FERMI_MESH
    call PLT.memcpy
    lea rdi, [r15 + FO_MVP]
    mov rsi, r14
    lea rdx, [rsp + 64]
    call fm_mul
    lea rdi, [r15 + FO_MODEL]
    lea rsi, [rsp + 64]
    mov edx, 64
    call PLT.memcpy
    mov dword [r15 + FO_AMB], 0x3E3851EC    ; 0.18
    mov dword [r15 + FO_DIF], 0x3F51EB85    ; 0.82
    mov dword [r15 + FO_SPEC], 0x3F733333   ; 0.95
    mov dword [r15 + FO_TEXW], 0
    mov dword [r15 + FO_ALPHA], 0x3F800000
    mov [r15 + FO_TEXSLOT], r13d
    mov dword [r15 + FO_FLAGS], 13
    ; Object 2: checkerboard floor
    lea rdi, [rsp + 128]        ; M2
    call fm_ident
    lea r15, [rbx + SZ_FERMI_3D_OBJ * 2]
    mov rdi, r15
    lea rsi, [r12 + SZ_FERMI_MESH * 2]
    mov edx, SZ_FERMI_MESH
    call PLT.memcpy
    lea rdi, [r15 + FO_MVP]
    mov rsi, r14
    lea rdx, [rsp + 128]
    call fm_mul
    lea rdi, [r15 + FO_MODEL]
    lea rsi, [rsp + 128]
    mov edx, 64
    call PLT.memcpy
    mov dword [r15 + FO_AMB], 0x3E75C28F    ; 0.24
    mov dword [r15 + FO_DIF], 0x3F428F5C    ; 0.76
    mov dword [r15 + FO_SPEC], 0x3E4CCCCD   ; 0.20
    mov dword [r15 + FO_TEXW], 0x3F800000   ; 1.0
    mov dword [r15 + FO_ALPHA], 0x3F800000
    mov [r15 + FO_TEXSLOT], r13d
    mov dword [r15 + FO_FLAGS], 13
    add rsp, 344
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fv_build_objs

include 'fermi_viewer_main.inc'

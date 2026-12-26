; =============================================================================
; libgl_ffp_p5.inc - Translate, Scale, Rotate, Light, Material & glReadPixels
; =============================================================================

pfunc glTranslatef
    push rbx
    sub rsp, 88                 ; [0..63]=t, [64..75]=x,y,z
    movss [rsp + 64], xmm0
    movss [rsp + 68], xmm1
    movss [rsp + 72], xmm2
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    mov rdi, rsp
    call fglx_cm_ident
    mov eax, [rsp + 64]
    mov [rsp + 48], eax
    mov eax, [rsp + 68]
    mov [rsp + 52], eax
    mov eax, [rsp + 72]
    mov [rsp + 56], eax
    mov rdi, rbx
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rsp
    call fglx_cm_mul
.r: add rsp, 88
    pop rbx
    pret
pendfunc glTranslatef

pfunc glScalef
    push rbx
    sub rsp, 88
    movss [rsp + 64], xmm0
    movss [rsp + 68], xmm1
    movss [rsp + 72], xmm2
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    mov rdi, rsp
    call fglx_cm_ident
    mov eax, [rsp + 64]
    mov [rsp + 0], eax
    mov eax, [rsp + 68]
    mov [rsp + 20], eax
    mov eax, [rsp + 72]
    mov [rsp + 40], eax
    mov rdi, rbx
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rsp
    call fglx_cm_mul
.r: add rsp, 88
    pop rbx
    pret
pendfunc glScalef

pfunc glRotatef
    push rbx
    sub rsp, 104                ; [0..63]=r, [64..79]=ang,x,y,z, [80]=sn, [84]=cs
    movss [rsp + 64], xmm0
    movss [rsp + 68], xmm1
    movss [rsp + 72], xmm2
    movss [rsp + 76], xmm3
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    movss xmm1, [rsp + 68]
    movss xmm2, [rsp + 72]
    movss xmm3, [rsp + 76]
    movaps xmm4, xmm1
    mulss xmm4, xmm1
    movaps xmm5, xmm2
    mulss xmm5, xmm2
    addss xmm4, xmm5
    movaps xmm5, xmm3
    mulss xmm5, xmm3
    addss xmm4, xmm5
    sqrtss xmm4, xmm4           ; l
    ucomiss xmm4, [k_f_eps]
    jb .r
    divss xmm1, xmm4
    divss xmm2, xmm4
    divss xmm3, xmm4
    movss [rsp + 68], xmm1      ; x
    movss [rsp + 72], xmm2      ; y
    movss [rsp + 76], xmm3      ; z
    movss xmm0, [rsp + 64]
    mulss xmm0, [k_f_deg2rad]   ; rad
    lea rdi, [rsp + 80]         ; &sn
    lea rsi, [rsp + 84]         ; &cs
    call PLT.sincosf
    movss xmm0, [rsp + 68]      ; x
    movss xmm1, [rsp + 72]      ; y
    movss xmm2, [rsp + 76]      ; z
    movss xmm3, [rsp + 80]      ; sn
    movss xmm4, [rsp + 84]      ; cs
    movss xmm5, [k_f_one]
    subss xmm5, xmm4            ; ic = 1 - cs
    ; col 0: x*x*ic+cs, y*x*ic+z*sn, z*x*ic-y*sn, 0
    movaps xmm6, xmm0
    mulss xmm6, xmm5            ; x*ic
    movaps xmm7, xmm0
    mulss xmm7, xmm6
    addss xmm7, xmm4
    movss [rsp + 0], xmm7
    movaps xmm7, xmm1
    mulss xmm7, xmm6
    movaps xmm8, xmm2
    mulss xmm8, xmm3
    addss xmm7, xmm8
    movss [rsp + 4], xmm7
    movaps xmm7, xmm2
    mulss xmm7, xmm6
    movaps xmm8, xmm1
    mulss xmm8, xmm3
    subss xmm7, xmm8
    movss [rsp + 8], xmm7
    mov dword [rsp + 12], 0
    ; col 1: x*y*ic-z*sn, y*y*ic+cs, z*y*ic+x*sn, 0
    movaps xmm6, xmm1
    mulss xmm6, xmm5            ; y*ic
    movaps xmm7, xmm0
    mulss xmm7, xmm6
    movaps xmm8, xmm2
    mulss xmm8, xmm3
    subss xmm7, xmm8
    movss [rsp + 16], xmm7
    movaps xmm7, xmm1
    mulss xmm7, xmm6
    addss xmm7, xmm4
    movss [rsp + 20], xmm7
    movaps xmm7, xmm2
    mulss xmm7, xmm6
    movaps xmm8, xmm0
    mulss xmm8, xmm3
    addss xmm7, xmm8
    movss [rsp + 24], xmm7
    mov dword [rsp + 28], 0
    ; col 2: x*z*ic+y*sn, y*z*ic-x*sn, z*z*ic+cs, 0
    movaps xmm6, xmm2
    mulss xmm6, xmm5            ; z*ic
    movaps xmm7, xmm0
    mulss xmm7, xmm6
    movaps xmm8, xmm1
    mulss xmm8, xmm3
    addss xmm7, xmm8
    movss [rsp + 32], xmm7
    movaps xmm7, xmm1
    mulss xmm7, xmm6
    movaps xmm8, xmm0
    mulss xmm8, xmm3
    subss xmm7, xmm8
    movss [rsp + 36], xmm7
    movaps xmm7, xmm2
    mulss xmm7, xmm6
    addss xmm7, xmm4
    movss [rsp + 40], xmm7
    mov dword [rsp + 44], 0
    ; col 3: 0, 0, 0, 1
    pxor xmm6, xmm6
    movups [rsp + 48], xmm6
    mov dword [rsp + 60], 0x3F800000
    mov rdi, rbx
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rsp
    call fglx_cm_mul
.r: add rsp, 104
    pop rbx
    pret
pendfunc glRotatef

include 'libgl_ffp_p6.inc'

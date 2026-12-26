; fermi_viewer_math.inc - fv_now_s & 4x4 matrix math (SSE2 scalar)

; static double fv_now_s(void)
plfunc fv_now_s
    sub rsp, 16
    mov edi, CLOCK_MONOTONIC
    mov rsi, rsp
    call PLT.clock_gettime
    cvtsi2sd xmm0, qword [rsp]
    cvtsi2sd xmm1, qword [rsp + 8]
    mulsd xmm1, [k_d_1e_9]
    addsd xmm0, xmm1
    add rsp, 16
    pret
pendfunc fv_now_s

; static void fm_ident(float m[16])
plfunc fm_ident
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
pendfunc fm_ident

; static void fm_mul(float out[16], const float a[16], const float b[16])
plfunc fm_mul
    push rbx
    push r12
    push r13
    sub rsp, 72                 ; [rsp..63]=r[16]
    mov rbx, rdi                ; out
    mov r12, rsi                ; a
    mov r13, rdx                ; b
    xor ecx, ecx                ; i = 0..3
.i_l:
    cmp ecx, 4
    jge .copy
    mov eax, ecx
    shl eax, 4                  ; i * 16 bytes
    xor edx, edx                ; j = 0..3
.j_l:
    cmp edx, 4
    jge .i_next
    movss xmm0, [r12 + rax]
    mulss xmm0, [r13 + rdx*4]
    movss xmm1, [r12 + rax + 4]
    mulss xmm1, [r13 + rdx*4 + 16]
    addss xmm0, xmm1
    movss xmm1, [r12 + rax + 8]
    mulss xmm1, [r13 + rdx*4 + 32]
    addss xmm0, xmm1
    movss xmm1, [r12 + rax + 12]
    mulss xmm1, [r13 + rdx*4 + 48]
    addss xmm0, xmm1
    lea rsi, [rax + rdx*4]
    movss [rsp + rsi], xmm0
    inc edx
    jmp .j_l
.i_next:
    inc ecx
    jmp .i_l
.copy:
    mov rdi, rbx
    mov rsi, rsp
    mov edx, 64
    call PLT.memcpy
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fm_mul

; static void fm_translate(float m[16], float x, float y, float z)
plfunc fm_translate
    pxor xmm3, xmm3
    movups [rdi], xmm3
    movups [rdi + 16], xmm3
    movups [rdi + 32], xmm3
    movups [rdi + 48], xmm3
    mov eax, 0x3F800000
    mov [rdi], eax
    mov [rdi + 20], eax
    mov [rdi + 40], eax
    mov [rdi + 60], eax
    movss [rdi + 12], xmm0
    movss [rdi + 28], xmm1
    movss [rdi + 44], xmm2
    pret
pendfunc fm_translate

; static void fm_rot_xy(float m[16], float rx, float ry)
plfunc fm_rot_xy
    push rbx
    sub rsp, 152                ; [rsp+0..63]=mx, [rsp+64..127]=my, [rsp+128..148]=rx,ry,cx,sx,cy,sy
    mov rbx, rdi
    movss [rsp + 128], xmm0     ; rx
    movss [rsp + 132], xmm1     ; ry
    call PLT.cosf
    movss [rsp + 136], xmm0     ; cx
    movss xmm0, [rsp + 128]
    call PLT.sinf
    movss [rsp + 140], xmm0     ; sx
    movss xmm0, [rsp + 132]
    call PLT.cosf
    movss [rsp + 144], xmm0     ; cy
    movss xmm0, [rsp + 132]
    call PLT.sinf
    movss [rsp + 148], xmm0     ; sy
    mov rdi, rsp
    call fm_ident
    lea rdi, [rsp + 64]
    call fm_ident
    movss xmm0, [rsp + 136]     ; cx
    movss xmm1, [rsp + 140]     ; sx
    movss [rsp + 20], xmm0      ; mx[5]=cx
    movss [rsp + 40], xmm0      ; mx[10]=cx
    movss [rsp + 36], xmm1      ; mx[9]=sx
    xorps xmm1, [k_f32_neg0]
    movss [rsp + 24], xmm1      ; mx[6]=-sx
    movss xmm0, [rsp + 144]     ; cy
    movss xmm1, [rsp + 148]     ; sy
    movss [rsp + 64], xmm0      ; my[0]=cy
    movss [rsp + 104], xmm0     ; my[10]=cy
    movss [rsp + 72], xmm1      ; my[2]=sy
    xorps xmm1, [k_f32_neg0]
    movss [rsp + 96], xmm1      ; my[8]=-sy
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [rsp + 64]
    call fm_mul
    add rsp, 152
    pop rbx
    pret
pendfunc fm_rot_xy

include 'fermi_viewer_math2.inc'

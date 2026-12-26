; =============================================================================
; libgl_ffp_p4.inc - glFrustum & glOrtho (SSE2 Double->Float Projection)
; =============================================================================

pfunc glFrustum
    push rbx
    sub rsp, 120                ; [0..63]=m, [64..111]=l,r,b,t,n,f
    movsd [rsp + 64], xmm0
    movsd [rsp + 72], xmm1
    movsd [rsp + 80], xmm2
    movsd [rsp + 88], xmm3
    movsd [rsp + 96], xmm4
    movsd [rsp + 104], xmm5
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    pxor xmm7, xmm7
    movups [rsp], xmm7
    movups [rsp + 16], xmm7
    movups [rsp + 32], xmm7
    movups [rsp + 48], xmm7
    movsd xmm0, [rsp + 64]      ; l
    movsd xmm1, [rsp + 72]      ; r
    movsd xmm2, [rsp + 80]      ; b
    movsd xmm3, [rsp + 88]      ; t
    movsd xmm4, [rsp + 96]      ; n
    movsd xmm5, [rsp + 104]     ; f
    movsd xmm6, [k_d_two]
    mulsd xmm6, xmm4            ; 2*n
    movsd xmm7, xmm1
    subsd xmm7, xmm0            ; r-l
    movsd xmm8, xmm6
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 0], xmm8       ; m[0]
    movsd xmm8, xmm1
    addsd xmm8, xmm0            ; r+l
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 32], xmm8      ; m[8]
    movsd xmm7, xmm3
    subsd xmm7, xmm2            ; t-b
    movsd xmm8, xmm6
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 20], xmm8      ; m[5]
    movsd xmm8, xmm3
    addsd xmm8, xmm2            ; t+b
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 36], xmm8      ; m[9]
    movsd xmm7, xmm5
    subsd xmm7, xmm4            ; f-n
    movsd xmm8, xmm5
    addsd xmm8, xmm4            ; f+n
    pxor xmm9, xmm9
    subsd xmm9, xmm8            ; -(f+n)
    divsd xmm9, xmm7
    cvtsd2ss xmm9, xmm9
    movss [rsp + 40], xmm9      ; m[10]
    mov dword [rsp + 44], 0xBF800000 ; m[11] = -1.0f
    movsd xmm8, [k_d_ntwo]
    mulsd xmm8, xmm5
    mulsd xmm8, xmm4
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 56], xmm8      ; m[14]
    mov rdi, rbx
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rsp
    call fglx_cm_mul
.r: add rsp, 120
    pop rbx
    pret
pendfunc glFrustum

pfunc glOrtho
    push rbx
    sub rsp, 120
    movsd [rsp + 64], xmm0
    movsd [rsp + 72], xmm1
    movsd [rsp + 80], xmm2
    movsd [rsp + 88], xmm3
    movsd [rsp + 96], xmm4
    movsd [rsp + 104], xmm5
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    pxor xmm7, xmm7
    movups [rsp], xmm7
    movups [rsp + 16], xmm7
    movups [rsp + 32], xmm7
    movups [rsp + 48], xmm7
    movsd xmm0, [rsp + 64]      ; l
    movsd xmm1, [rsp + 72]      ; r
    movsd xmm2, [rsp + 80]      ; b
    movsd xmm3, [rsp + 88]      ; t
    movsd xmm4, [rsp + 96]      ; n
    movsd xmm5, [rsp + 104]     ; f
    movsd xmm7, xmm1
    subsd xmm7, xmm0            ; r-l
    movsd xmm8, [k_d_two]
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 0], xmm8       ; m[0]
    movsd xmm8, xmm1
    addsd xmm8, xmm0
    pxor xmm9, xmm9
    subsd xmm9, xmm8
    divsd xmm9, xmm7
    cvtsd2ss xmm9, xmm9
    movss [rsp + 48], xmm9      ; m[12]
    movsd xmm7, xmm3
    subsd xmm7, xmm2            ; t-b
    movsd xmm8, [k_d_two]
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 20], xmm8      ; m[5]
    movsd xmm8, xmm3
    addsd xmm8, xmm2
    pxor xmm9, xmm9
    subsd xmm9, xmm8
    divsd xmm9, xmm7
    cvtsd2ss xmm9, xmm9
    movss [rsp + 52], xmm9      ; m[13]
    movsd xmm7, xmm5
    subsd xmm7, xmm4            ; f-n
    movsd xmm8, [k_d_ntwo]
    divsd xmm8, xmm7
    cvtsd2ss xmm8, xmm8
    movss [rsp + 40], xmm8      ; m[10]
    movsd xmm8, xmm5
    addsd xmm8, xmm4
    pxor xmm9, xmm9
    subsd xmm9, xmm8
    divsd xmm9, xmm7
    cvtsd2ss xmm9, xmm9
    movss [rsp + 56], xmm9      ; m[14]
    mov dword [rsp + 60], 0x3F800000 ; m[15] = 1.0f
    mov rdi, rbx
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rsp
    call fglx_cm_mul
.r: add rsp, 120
    pop rbx
    pret
pendfunc glOrtho

include 'libgl_ffp_p5.inc'

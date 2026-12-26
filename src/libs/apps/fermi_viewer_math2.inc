; fermi_viewer_math2.inc - fm_look_at & fm_persp

; static void fm_look_at(float m[16], const float e[3], const float c[3])
plfunc fm_look_at
    ; fx, fy, fz in xmm0, xmm1, xmm2
    movss xmm0, [rdx]
    subss xmm0, [rsi]
    movss xmm1, [rdx + 4]
    subss xmm1, [rsi + 4]
    movss xmm2, [rdx + 8]
    subss xmm2, [rsi + 8]
    movaps xmm3, xmm0
    mulss xmm3, xmm3
    movaps xmm4, xmm1
    mulss xmm4, xmm4
    addss xmm3, xmm4
    movaps xmm4, xmm2
    mulss xmm4, xmm4
    addss xmm3, xmm4
    sqrtss xmm3, xmm3           ; fl
    divss xmm0, xmm3            ; fx
    divss xmm1, xmm3            ; fy
    divss xmm2, xmm3            ; fz
    ; sx = -fz, sy = 0, sz = fx
    movaps xmm4, xmm2
    xorps xmm4, [k_f32_neg0]    ; sx = -fz
    movaps xmm5, xmm0           ; sz = fx
    movaps xmm3, xmm4
    mulss xmm3, xmm3
    movaps xmm6, xmm5
    mulss xmm6, xmm6
    addss xmm3, xmm6
    sqrtss xmm3, xmm3           ; sl
    divss xmm4, xmm3            ; sx
    divss xmm5, xmm3            ; sz
    ; ux = -sz*fy, uy = sz*fx - sx*fz, uz = sx*fy
    movaps xmm6, xmm5
    mulss xmm6, xmm1
    xorps xmm6, [k_f32_neg0]    ; ux
    movaps xmm7, xmm5
    mulss xmm7, xmm0
    movaps xmm8, xmm4
    mulss xmm8, xmm2
    subss xmm7, xmm8            ; uy
    movaps xmm8, xmm4
    mulss xmm8, xmm1            ; uz
    ; Row 0: sx, 0, sz, -(sx*e0 + sz*e2)
    movss [rdi], xmm4
    mov dword [rdi + 4], 0
    movss [rdi + 8], xmm5
    movaps xmm9, xmm4
    mulss xmm9, [rsi]
    movaps xmm10, xmm5
    mulss xmm10, [rsi + 8]
    addss xmm9, xmm10
    xorps xmm9, [k_f32_neg0]
    movss [rdi + 12], xmm9
    ; Row 1: ux, uy, uz, -(ux*e0 + uy*e1 + uz*e2)
    movss [rdi + 16], xmm6
    movss [rdi + 20], xmm7
    movss [rdi + 24], xmm8
    movaps xmm9, xmm6
    mulss xmm9, [rsi]
    movaps xmm10, xmm7
    mulss xmm10, [rsi + 4]
    addss xmm9, xmm10
    movaps xmm10, xmm8
    mulss xmm10, [rsi + 8]
    addss xmm9, xmm10
    xorps xmm9, [k_f32_neg0]
    movss [rdi + 28], xmm9
    ; Row 2: -fx, -fy, -fz, +(fx*e0 + fy*e1 + fz*e2)
    movaps xmm9, xmm0
    mulss xmm9, [rsi]
    movaps xmm10, xmm1
    mulss xmm10, [rsi + 4]
    addss xmm9, xmm10
    movaps xmm10, xmm2
    mulss xmm10, [rsi + 8]
    addss xmm9, xmm10
    xorps xmm0, [k_f32_neg0]
    xorps xmm1, [k_f32_neg0]
    xorps xmm2, [k_f32_neg0]
    movss [rdi + 32], xmm0
    movss [rdi + 36], xmm1
    movss [rdi + 40], xmm2
    movss [rdi + 44], xmm9
    ; Row 3: 0, 0, 0, 1
    mov dword [rdi + 48], 0
    mov dword [rdi + 52], 0
    mov dword [rdi + 56], 0
    mov dword [rdi + 60], 0x3F800000
    pret
pendfunc fm_look_at

; static void fm_persp(float m[16], float fov_deg, float asp, float zn, float zf)
plfunc fm_persp
    push rbx
    sub rsp, 24                 ; [rsp]=asp, [rsp+4]=zn, [rsp+8]=zf
    mov rbx, rdi
    movss [rsp], xmm1
    movss [rsp + 4], xmm2
    movss [rsp + 8], xmm3
    mulss xmm0, [k_f32_deg_hr]
    call PLT.tanf
    movss xmm1, [k_f32_1]
    divss xmm1, xmm0            ; f
    pxor xmm0, xmm0
    movups [rbx], xmm0
    movups [rbx + 16], xmm0
    movups [rbx + 32], xmm0
    movups [rbx + 48], xmm0
    movaps xmm2, xmm1
    divss xmm2, [rsp]           ; f / asp
    movss [rbx], xmm2
    movss [rbx + 20], xmm1      ; f
    movss xmm2, [rsp + 4]       ; zn
    movss xmm3, [rsp + 8]       ; zf
    movaps xmm4, xmm2
    subss xmm4, xmm3            ; zn - zf
    movaps xmm5, xmm3
    addss xmm5, xmm2            ; zf + zn
    divss xmm5, xmm4
    movss [rbx + 40], xmm5
    movss xmm5, [k_f32_2]
    mulss xmm5, xmm3
    mulss xmm5, xmm2
    divss xmm5, xmm4
    movss [rbx + 44], xmm5
    mov dword [rbx + 56], 0xBF800000 ; -1.0f
    add rsp, 24
    pop rbx
    pret
pendfunc fm_persp

include 'fermi_viewer_mesh.inc'

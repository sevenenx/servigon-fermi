; fermi_viewer_mesh.inc - fm_make_torus & fm_make_sphere

; static uint32_t fm_make_torus(**vout, **iout, nu, nv, float R, float r)
; Locals (5 callee=40B, sub rsp, 72 -> 112B aligned):
;  [rsp+0]=vout, [rsp+8]=iout, [rsp+16]=nu, [rsp+20]=nv, [rsp+24]=R, [rsp+28]=r,
;  [rsp+32]=u, [rsp+36]=cu, [rsp+40]=su, [rsp+44]=t, [rsp+48]=ct, [rsp+52]=st,
;  [rsp+56]=nidx, [rsp+60]=k, [rsp+64]=col_g
plfunc fm_make_torus
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72
    mov [rsp], rdi
    mov [rsp + 8], rsi
    mov [rsp + 16], edx
    mov [rsp + 20], ecx
    movss [rsp + 24], xmm0
    movss [rsp + 28], xmm1
    lea eax, [edx + 1]
    lea r8d, [ecx + 1]
    imul eax, r8d
    shl rax, 4                  ; nvtx * 16
    mov rdi, rax
    mov esi, 4
    call PLT.calloc
    mov rbx, rax                ; v
    mov eax, [rsp + 16]
    imul eax, [rsp + 20]
    imul eax, eax, 6
    mov [rsp + 56], eax         ; nidx
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    mov r12, rax                ; idx
    mov dword [rsp + 60], 0     ; k = 0
    xor r13d, r13d              ; i = 0..nu
.ti_l:
    cmp r13d, [rsp + 16]
    jg .t_idx
    cvtsi2ss xmm0, r13d
    mulss xmm0, [k_f32_tau]
    cvtsi2ss xmm1, dword [rsp + 16]
    divss xmm0, xmm1
    movss [rsp + 32], xmm0      ; u
    call PLT.cosf
    movss [rsp + 36], xmm0      ; cu
    movss xmm0, [rsp + 32]
    call PLT.sinf
    movss [rsp + 40], xmm0      ; su
    movss xmm0, [rsp + 32]
    addss xmm0, [k_f32_140]
    call PLT.sinf
    mulss xmm0, [k_f32_035]
    addss xmm0, [k_f32_050]
    movss [rsp + 64], xmm0      ; col_g
    xor r14d, r14d              ; j = 0..nv
.tj_l:
    cmp r14d, [rsp + 20]
    jg .ti_next
    cvtsi2ss xmm0, r14d
    mulss xmm0, [k_f32_tau]
    cvtsi2ss xmm1, dword [rsp + 20]
    divss xmm0, xmm1
    movss [rsp + 44], xmm0      ; t
    call PLT.cosf
    movss [rsp + 48], xmm0      ; ct
    movss xmm0, [rsp + 44]
    call PLT.sinf
    movss [rsp + 52], xmm0      ; st
    movss xmm0, [rsp + 44]
    addss xmm0, [k_f32_240]
    call PLT.sinf
    mulss xmm0, [k_f32_035]
    addss xmm0, [k_f32_062]     ; col_b in xmm0
    mov eax, [rsp + 60]
    inc dword [rsp + 60]
    shl rax, 6                  ; k * 64
    lea r15, [rbx + rax]        ; p
    movss xmm1, [rsp + 28]      ; r
    movss xmm2, [rsp + 48]      ; ct
    mulss xmm2, xmm1            ; r*ct
    addss xmm2, [rsp + 24]      ; R + r*ct
    movaps xmm3, xmm2
    mulss xmm3, [rsp + 36]
    movss [r15], xmm3           ; p[0]
    movss xmm3, [rsp + 52]
    mulss xmm3, xmm1
    movss [r15 + 4], xmm3       ; p[1]
    mulss xmm2, [rsp + 40]
    movss [r15 + 8], xmm2       ; p[2]
    mov dword [r15 + 12], 0x3F800000
    movss xmm2, [rsp + 48]      ; ct
    movaps xmm3, xmm2
    mulss xmm3, [rsp + 36]
    movss [r15 + 16], xmm3      ; p[4]
    movss xmm3, [rsp + 52]
    movss [r15 + 20], xmm3      ; p[5]
    mulss xmm2, [rsp + 40]
    movss [r15 + 24], xmm2      ; p[6]
    mov dword [r15 + 28], 0
    movss xmm2, [rsp + 36]      ; cu
    mulss xmm2, [k_f32_040]
    addss xmm2, [k_f32_055]
    movss [r15 + 32], xmm2      ; p[8]
    mov eax, [rsp + 64]
    mov [r15 + 36], eax         ; p[9]
    movss [r15 + 40], xmm0      ; p[10]
    mov dword [r15 + 44], 0x3F800000
    cvtsi2ss xmm2, r13d
    mulss xmm2, [k_f32_4]
    cvtsi2ss xmm3, dword [rsp + 16]
    divss xmm2, xmm3
    movss [r15 + 48], xmm2      ; p[12]
    cvtsi2ss xmm2, r14d
    mulss xmm2, [k_f32_2]
    cvtsi2ss xmm3, dword [rsp + 20]
    divss xmm2, xmm3
    movss [r15 + 52], xmm2      ; p[13]
    inc r14d
    jmp .tj_l
.ti_next:
    inc r13d
    jmp .ti_l
.t_idx:
    mov r8d, [rsp + 20]
    inc r8d                     ; s = nv + 1
    xor r9d, r9d                ; q = 0
    xor ecx, ecx                ; i = 0..nu-1
.idx_i:
    cmp ecx, [rsp + 16]
    jge .t_done
    xor edx, edx                ; j = 0..nv-1
.idx_j:
    cmp edx, [rsp + 20]
    jge .idx_in
    mov eax, ecx
    imul eax, r8d
    add eax, edx                ; a
    lea esi, [eax + r8d]        ; b
    lea edi, [esi + 1]          ; c
    lea r10d, [eax + 1]         ; d
    mov [r12 + r9*4], eax
    mov [r12 + r9*4 + 4], esi
    mov [r12 + r9*4 + 8], edi
    mov [r12 + r9*4 + 12], eax
    mov [r12 + r9*4 + 16], edi
    mov [r12 + r9*4 + 20], r10d
    add r9d, 6
    inc edx
    jmp .idx_j
.idx_in:
    inc ecx
    jmp .idx_i
.t_done:
    mov rax, [rsp]
    mov [rax], rbx
    mov rax, [rsp + 8]
    mov [rax], r12
    mov eax, [rsp + 56]
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fm_make_torus

include 'fermi_viewer_mesh2.inc'

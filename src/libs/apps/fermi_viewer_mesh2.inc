; fermi_viewer_mesh2.inc - fm_make_sphere, checker, rgba->xrgb, up_mesh, floor

; static uint32_t fm_make_sphere(**vout, **iout, lat, lon, rad, cr, cg, cb)
; Locals (5 callee=40B, sub rsp, 72 -> 112B aligned):
;  [rsp+0]=vout, [rsp+8]=iout, [rsp+16]=lat, [rsp+20]=lon, [rsp+24]=rad,
;  [rsp+28]=cr, [rsp+32]=cg, [rsp+36]=cb, [rsp+40]=th, [rsp+44]=st, [rsp+48]=ct,
;  [rsp+52]=ph, [rsp+56]=nidx, [rsp+60]=k, [rsp+64]=cph
plfunc fm_make_sphere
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
    movss [rsp + 32], xmm2
    movss [rsp + 36], xmm3
    lea eax, [edx + 1]
    lea r8d, [ecx + 1]
    imul eax, r8d
    shl rax, 4
    mov rdi, rax
    mov esi, 4
    call PLT.calloc
    mov rbx, rax                ; v
    mov eax, [rsp + 16]
    imul eax, [rsp + 20]
    imul eax, eax, 6
    mov [rsp + 56], eax
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    mov r12, rax                ; idx
    mov dword [rsp + 60], 0
    xor r13d, r13d              ; i = 0..lat
.si_l:
    cmp r13d, [rsp + 16]
    jg .s_idx
    cvtsi2ss xmm0, r13d
    mulss xmm0, [k_f32_pi]
    cvtsi2ss xmm1, dword [rsp + 16]
    divss xmm0, xmm1
    movss [rsp + 40], xmm0      ; th
    call PLT.sinf
    movss [rsp + 44], xmm0      ; st
    movss xmm0, [rsp + 40]
    call PLT.cosf
    movss [rsp + 48], xmm0      ; ct
    xor r14d, r14d              ; j = 0..lon
.sj_l:
    cmp r14d, [rsp + 20]
    jg .si_next
    cvtsi2ss xmm0, r14d
    mulss xmm0, [k_f32_tau]
    cvtsi2ss xmm1, dword [rsp + 20]
    divss xmm0, xmm1
    movss [rsp + 52], xmm0      ; ph
    call PLT.cosf
    movss [rsp + 64], xmm0      ; cph
    movss xmm0, [rsp + 52]
    call PLT.sinf               ; sph in xmm0
    mov eax, [rsp + 60]
    inc dword [rsp + 60]
    shl rax, 6
    lea r15, [rbx + rax]
    movss xmm1, [rsp + 44]      ; st
    movss xmm2, [rsp + 64]      ; cph
    mulss xmm2, xmm1            ; nx
    movss xmm3, [rsp + 48]      ; ny = ct
    mulss xmm0, xmm1            ; nz = st * sph
    movss xmm4, [rsp + 24]      ; rad
    movaps xmm5, xmm2
    mulss xmm5, xmm4
    movss [r15], xmm5
    movaps xmm5, xmm3
    mulss xmm5, xmm4
    movss [r15 + 4], xmm5
    movaps xmm5, xmm0
    mulss xmm5, xmm4
    movss [r15 + 8], xmm5
    mov dword [r15 + 12], 0x3F800000
    movss [r15 + 16], xmm2
    movss [r15 + 20], xmm3
    movss [r15 + 24], xmm0
    mov dword [r15 + 28], 0
    mov eax, [rsp + 28]
    mov [r15 + 32], eax
    mov eax, [rsp + 32]
    mov [r15 + 36], eax
    mov eax, [rsp + 36]
    mov [r15 + 40], eax
    mov dword [r15 + 44], 0x3F800000
    cvtsi2ss xmm1, r14d
    cvtsi2ss xmm2, dword [rsp + 20]
    divss xmm1, xmm2
    movss [r15 + 48], xmm1
    cvtsi2ss xmm1, r13d
    cvtsi2ss xmm2, dword [rsp + 16]
    divss xmm1, xmm2
    movss [r15 + 52], xmm1
    inc r14d
    jmp .sj_l
.si_next:
    inc r13d
    jmp .si_l
.s_idx:
    mov r8d, [rsp + 20]
    inc r8d                     ; s = lon + 1
    xor r9d, r9d                ; q = 0
    xor ecx, ecx
.sidx_i:
    cmp ecx, [rsp + 16]
    jge .s_done
    xor edx, edx
.sidx_j:
    cmp edx, [rsp + 20]
    jge .sidx_in
    mov eax, ecx
    imul eax, r8d
    add eax, edx
    lea esi, [eax + r8d]
    lea edi, [esi + 1]
    lea r10d, [eax + 1]
    mov [r12 + r9*4], eax
    mov [r12 + r9*4 + 4], esi
    mov [r12 + r9*4 + 8], edi
    mov [r12 + r9*4 + 12], eax
    mov [r12 + r9*4 + 16], edi
    mov [r12 + r9*4 + 20], r10d
    add r9d, 6
    inc edx
    jmp .sidx_j
.sidx_in:
    inc ecx
    jmp .sidx_i
.s_done:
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
pendfunc fm_make_sphere

include 'fermi_viewer_scene.inc'

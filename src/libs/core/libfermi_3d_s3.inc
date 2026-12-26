pfunc fermi_3d_render
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [0]=ctx, [8]=count, [16]=light3, [24]=cam3, [32]=pb
    mov [rsp], rdi              ; ctx
    mov r12, rsi                ; st
    mov r13, rdx                ; objs
    mov [rsp + 8], ecx          ; count
    mov [rsp + 16], r8          ; light3
    mov [rsp + 24], r9          ; cam3
    lea r15, [rdi + OFF_FC_PB]  ; reusable ctx->pb[3600] cursor
    mov [rsp + 32], r15
    ; Emit begin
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
    pb_inc SUBCH_3D, 0x0E00, 3
    pb_w 1
    pb_w edx
    pb_w esi
    pb_inc SUBCH_3D, 0x0D80, 4
    mov rax, [rbp + 16]         ; clear4
    mov edi, [rax]
    pb_w edi
    mov edi, [rax + 4]
    pb_w edi
    mov edi, [rax + 8]
    pb_w edi
    mov edi, [rax + 12]
    pb_w edi
    pb_inc SUBCH_3D, 0x0D90, 1
    pb_w 0x3F800000
    pb_inc SUBCH_3D, 0x19D0, 1
    pb_w 0x3D
    pb_inc SUBCH_3D, 0x1608, 2
    pb_w 0
    pb_w 0x20100000
    pb_inc SUBCH_3D, 0x021C, 1
    pb_w 0x1111
    pb_inc SUBCH_3D, 0x2040, 2
    pb_w 0x11
    mov eax, [r12 + OFF_3D_VP]
    pb_w eax
    pb_inc SUBCH_3D, 0x204C, 1
    pb_w 32
    pb_inc SUBCH_3D, 0x2140, 2
    pb_w 0x51
    mov eax, [r12 + OFF_3D_FP]
    pb_w eax
    pb_inc SUBCH_3D, 0x214C, 1
    pb_w 20
    pb_inc SUBCH_3D, 0x1160, 4
    pb_w 0x38200000
    pb_w 0x38200800
    pb_w 0x38201000
    pb_w 0x38201800
    pb_inc SUBCH_3D, 0x130C, 1
    pb_w 0x201
    ; Emit objects
    xor r14d, r14d              ; i = 0

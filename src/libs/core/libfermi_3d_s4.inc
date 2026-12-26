.obj_l:
    cmp r14d, [rsp + 8]
    jae .obj_done
    imul rax, r14, SZ_F3DOBJ
    lea rbx, [r13 + rax]        ; o
    pb_inc SUBCH_3D, 0x0110, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x2380, 4
    pb_w 256
    pb_w 0
    pb_w VA_CB0_VP
    pb_w 0
    pb_noninc SUBCH_3D, 0x2390, 32
    mov rdi, r15
    lea rsi, [rbx + OFF_O_MVP]
    mov ecx, 32
    rep movsd
    mov r15, rdi
    pb_inc SUBCH_3D, 0x2410, 1
    pb_w 1
    pb_inc SUBCH_3D, 0x2380, 4
    pb_w 256
    pb_w 0
    pb_w VA_CB0_FP
    pb_w 0
    pb_noninc SUBCH_3D, 0x2390, 12
    mov rsi, [rsp + 16]         ; light3
    mov eax, [rsi]
    pb_w eax
    mov eax, [rsi + 4]
    pb_w eax
    mov eax, [rsi + 8]
    pb_w eax
    mov eax, [rbx + OFF_O_AMB]
    pb_w eax
    mov rsi, [rsp + 24]         ; cam3
    mov eax, [rsi]
    pb_w eax
    mov eax, [rsi + 4]
    pb_w eax
    mov eax, [rsi + 8]
    pb_w eax
    mov eax, [rbx + OFF_O_AMB + 4]
    pb_w eax
    mov eax, [rbx + OFF_O_AMB + 8]
    pb_w eax
    mov eax, [rbx + OFF_O_AMB + 12]
    pb_w eax
    mov eax, [rbx + OFF_O_AMB + 16]
    pb_w eax
    pb_w 0
    pb_inc SUBCH_3D, 0x2490, 1
    pb_w 1
    mov eax, [rbx + OFF_O_TEX]
    mov ecx, eax
    shl ecx, 9
    or ecx, 1
    pb_inc SUBCH_3D, 0x2484, 1
    pb_w ecx
    shl eax, 12
    or eax, 1
    pb_inc SUBCH_3D, 0x2480, 1
    pb_w eax
    mov edx, [rbx + OFF_O_FLG]
    xor eax, eax
    test edx, 4
    setnz al
    pb_inc SUBCH_3D, 0x12CC, 1
    pb_w eax
    xor eax, eax
    test edx, 8
    setnz al
    pb_inc SUBCH_3D, 0x12E8, 1
    pb_w eax
    xor eax, eax
    test edx, 1
    setnz al
    pb_inc SUBCH_3D, 0x1918, 1
    pb_w eax
    test edx, 2
    jz .no_bl
    pb_inc SUBCH_3D, 0x1340, 5
    pb_w 0x8006
    pb_w 0x4302
    pb_w 0x4303
    pb_w 0x8006
    pb_w 0x4001
    pb_inc SUBCH_3D, 0x1358, 3
    pb_w 0x4303
    pb_w 1
    pb_w 1
    jmp .vtx
.no_bl:
    pb_inc SUBCH_3D, 0x135C, 2
    pb_w 0
    pb_w 0
.vtx:
    mov rax, [rbx + OFF_O_VVA]
    mov ecx, [rbx + OFF_O_VBY]
    lea rdx, [rax + rcx - 1]
    pb_inc SUBCH_3D, 0x1C00, 3
    pb_w 0x1040
    mov rcx, rax
    shr rcx, 32
    pb_w ecx
    pb_w eax
    pb_inc SUBCH_3D, 0x1F00, 2
    mov rcx, rdx
    shr rcx, 32
    pb_w ecx
    pb_w edx
    mov rax, [rbx + OFF_O_IVA]
    mov ecx, [rbx + OFF_O_IBY]
    lea rdx, [rax + rcx - 1]
    pb_inc SUBCH_3D, 0x17C8, 5
    mov rcx, rax
    shr rcx, 32
    pb_w ecx
    pb_w eax
    mov rcx, rdx
    shr rcx, 32
    pb_w ecx
    pb_w edx
    pb_w 2
    pb_inc SUBCH_3D, 0x1618, 1
    pb_w 4
    pb_inc SUBCH_3D, 0x17DC, 2
    pb_w 0
    mov eax, [rbx + OFF_O_ICNT]
    pb_w eax
    pb_inc SUBCH_3D, 0x1614, 1
    pb_w 0
    inc r14d
    jmp .obj_l
.obj_done:
    pb_inc SUBCH_3D, 0x1538, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x12CC, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x135C, 2
    pb_w 0
    pb_w 0
    pb_inc SUBCH_3D, 0x1918, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x1114, 1
    pb_w 0
    cmp dword [rbp + 24], 0     ; detile
    je .push
    pb_inc SUBCH_3D, 0x0110, 1
    pb_w 0
    pb_inc SUBCH_M2MF, 0x0204, 5
    pb_w TILE_16GOB
    mov eax, [r12 + OFF_3D_P]
    pb_w eax
    mov ecx, [r12 + OFF_3D_H]
    pb_w ecx
    pb_w 1
    pb_w 0
    pb_inc SUBCH_M2MF, 0x0318, 1
    pb_w eax
    pb_inc SUBCH_M2MF, 0x030C, 2
    mov rdx, [r12 + OFF_3D_RTBL]
    mov rdi, rdx
    shr rdi, 32
    pb_w edi
    pb_w edx
    pb_inc SUBCH_M2MF, 0x0238, 2
    mov rdx, [r12 + OFF_3D_FB]
    mov rdi, rdx
    shr rdi, 32
    pb_w edi
    pb_w edx
    pb_inc SUBCH_M2MF, 0x0344, 2
    pb_w 0
    pb_w 0
    pb_inc SUBCH_M2MF, 0x031C, 2
    pb_w eax
    pb_w ecx
    pb_inc SUBCH_M2MF, 0x0300, 1
    pb_w 0x00100100

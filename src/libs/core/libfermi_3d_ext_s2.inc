.dr_l:
    cmp r14d, [rsp + 8]
    jae .dr_done
    mov rax, r15
    sub rax, [rsp + 16]
    shr rax, 2
    cmp eax, 3380
    jae .dr_done
    imul rax, r14, SZ_F3DDRW
    lea rbx, [r13 + rax]        ; d
    pb_inc SUBCH_3D, 0x0110, 1
    pb_w 0
    pb_inc SUBCH_3D, 0x2040, 2
    pb_w 0x11
    mov eax, [rbx + OFF_D_VPO]
    pb_w eax
    mov eax, [rbx + OFF_D_VPG]
    test eax, eax
    mov ecx, 32
    cmovz eax, ecx
    pb_inc SUBCH_3D, 0x204C, 1
    pb_w eax
    pb_inc SUBCH_3D, 0x2140, 2
    pb_w 0x51
    mov eax, [rbx + OFF_D_FPO]
    pb_w eax
    mov eax, [rbx + OFF_D_FPG]
    test eax, eax
    cmovz eax, ecx
    pb_inc SUBCH_3D, 0x214C, 1
    pb_w eax
    mov rsi, [rbx + OFF_D_VPCB]
    test rsi, rsi
    jz .fp_cb
    mov ecx, [rbx + OFF_D_VPW]
    test ecx, ecx
    jz .fp_cb
    cmp ecx, 64
    mov eax, 64
    cmova ecx, eax
    pb_inc SUBCH_3D, 0x2380, 4
    pb_w 256
    pb_w 0
    pb_w VA_CB0_VP
    pb_w 0
    mov eax, ecx
    shl eax, 16
    or eax, (3 shl 29) or (SUBCH_3D shl 13) or (0x2390 shr 2)
    pb_w eax
    mov rdi, r15
    rep movsd
    mov r15, rdi
    pb_inc SUBCH_3D, 0x2410, 1
    pb_w 1
.fp_cb:
    mov rsi, [rbx + OFF_D_FPCB]
    test rsi, rsi
    jz .tex
    mov ecx, [rbx + OFF_D_FPW]
    test ecx, ecx
    jz .tex
    cmp ecx, 64
    mov eax, 64
    cmova ecx, eax
    pb_inc SUBCH_3D, 0x2380, 4
    pb_w 256
    pb_w 0
    pb_w VA_CB0_FP
    pb_w 0
    mov eax, ecx
    shl eax, 16
    or eax, (3 shl 29) or (SUBCH_3D shl 13) or (0x2390 shr 2)
    pb_w eax
    mov rdi, r15
    rep movsd
    mov r15, rdi
    pb_inc SUBCH_3D, 0x2490, 1
    pb_w 1
.tex:
    mov eax, [rbx + OFF_D_TEX]
    mov ecx, eax
    shl ecx, 9
    or ecx, 1
    pb_inc SUBCH_3D, 0x2484, 1
    pb_w ecx
    shl eax, 12
    or eax, 1
    pb_inc SUBCH_3D, 0x2480, 1
    pb_w eax
    mov edx, [rbx + OFF_D_FLG]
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
    pb_inc SUBCH_3D, 0x1918, 3
    pb_w eax
    pb_w 0x0901
    pb_w 0x0405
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
    mov eax, [rbx + OFF_D_VSTR]
    test eax, eax
    mov ecx, 64
    cmovz eax, ecx
    and eax, 0xFFF
    or eax, 0x1000
    mov rdx, [rbx + OFF_O_VVA]
    mov ecx, [rbx + OFF_O_VBY]
    lea rsi, [rdx + rcx - 1]
    pb_inc SUBCH_3D, 0x1C00, 3
    pb_w eax
    mov rcx, rdx
    shr rcx, 32
    pb_w ecx
    pb_w edx
    pb_inc SUBCH_3D, 0x1F00, 2
    mov rcx, rsi
    shr rcx, 32
    pb_w ecx
    pb_w esi
    mov rdx, [rbx + OFF_O_IVA]
    test rdx, rdx
    jz .nonidx
    mov eax, [rbx + OFF_O_ICNT]
    test eax, eax
    jz .nonidx
    mov ecx, [rbx + OFF_O_IBY]
    lea rsi, [rdx + rcx - 1]
    pb_inc SUBCH_3D, 0x17C8, 5
    mov rcx, rdx
    shr rcx, 32
    pb_w ecx
    pb_w edx
    mov rcx, rsi
    shr rcx, 32
    pb_w ecx
    pb_w esi
    pb_w 2
    pb_inc SUBCH_3D, 0x1618, 1
    pb_w 4
    pb_inc SUBCH_3D, 0x17DC, 2
    pb_w 0
    pb_w eax
    pb_inc SUBCH_3D, 0x1614, 1
    pb_w 0
    jmp .dr_nx
.nonidx:
    pb_inc SUBCH_3D, 0x1618, 1
    pb_w 4
    pb_inc SUBCH_3D, 0x0D74, 2
    mov eax, [rbx + OFF_D_FVTX]
    pb_w eax
    mov eax, [rbx + OFF_D_VCNT]
    pb_w eax
    pb_inc SUBCH_3D, 0x1614, 1
    pb_w 0
.dr_nx:
    inc r14d
    jmp .dr_l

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
    ; v5.1 7-slot CB0 ring: emit WFI 0x0110 ONLY once every 7 draws (-85% stalls!)
    mov eax, r14d
    xor edx, edx
    mov ecx, 7
    div ecx                     ; edx = slot (0..6)
    mov r8d, edx
    shl r8d, 9                  ; r8d = slot * 512
    test edx, edx
    jnz .chk_vp
    test eax, eax
    jz .chk_vp
    pb_inc SUBCH_3D, 0x0110, 1
    pb_w 0
.chk_vp:
    ; v5.1 State-Delta-Cache: skip VP/FP/TEX/state methods when unchanged!
    mov eax, [rbx + OFF_D_VPO]
    cmp eax, [rsp + 24]
    je .chk_fp
    mov [rsp + 24], eax
    pb_inc SUBCH_3D, 0x2040, 2
    pb_w 0x11
    pb_w eax
    mov eax, [rbx + OFF_D_VPG]
    test eax, eax
    mov ecx, 32
    cmovz eax, ecx
    pb_inc SUBCH_3D, 0x204C, 1
    pb_w eax
.chk_fp:
    mov eax, [rbx + OFF_D_FPO]
    cmp eax, [rsp + 28]
    je .vp_cb
    mov [rsp + 28], eax
    pb_inc SUBCH_3D, 0x2140, 2
    pb_w 0x51
    pb_w eax
    mov eax, [rbx + OFF_D_FPG]
    test eax, eax
    mov ecx, 32
    cmovz eax, ecx
    pb_inc SUBCH_3D, 0x214C, 1
    pb_w eax
.vp_cb:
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
    lea eax, [r8d + VA_CB0_VP]
    pb_w eax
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
    lea eax, [r8d + VA_CB0_FP]
    pb_w eax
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
    cmp eax, [rsp + 32]
    je .chk_flg
    mov [rsp + 32], eax
    mov ecx, eax
    shl ecx, 9
    or ecx, 1
    pb_inc SUBCH_3D, 0x2484, 1
    pb_w ecx
    shl eax, 12
    or eax, 1
    pb_inc SUBCH_3D, 0x2480, 1
    pb_w eax
.chk_flg:
    mov edx, [rbx + OFF_D_FLG]
    cmp edx, [rsp + 36]
    je .vtx
    mov [rsp + 36], edx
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

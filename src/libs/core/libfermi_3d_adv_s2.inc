.rt_done:
    pb_m1 0x0F90, 1
    xor eax, eax
    cmp dword [rsp], 1
    seta al
    pb_m1 0x0FAC, eax
    pb_inc SUBCH_3D, 0x1A00, 4
    pb_w 0x1111
    pb_w 0x1111
    pb_w 0x1111
    pb_w 0x1111
    pb_m1 0x121C, r12d
    xor eax, eax
    cmp dword [rbx + OFF_AP_MSAA], 0
    setne al
    pb_m1 0x1534, eax
    shl eax, 1
    pb_m1 0x15D0, eax
    cmp dword [rsp + 16], 0     ; need_z
    je .no_z
    mov rax, FERMI_VA_TILED_Z
    mov rcx, FERMI_VA_TILED_Z24S8
    mov edx, 0x0A
    mov esi, 0x16
    cmp dword [rbx + OFF_AP_Z24], 0
    cmovnz rax, rcx
    cmovnz edx, esi
    pb_inc SUBCH_3D, 0x0FE0, 5
    mov rcx, rax
    shr rcx, 32
    pb_w ecx
    pb_w eax
    pb_w edx
    mov ecx, [rsp + 12]
    pb_w ecx
    pb_w 0
    pb_m1 0x1538, 1
    pb_inc SUBCH_3D, 0x1228, 3
    mov ecx, [rsp + 4]
    pb_w ecx
    mov ecx, [rsp + 8]
    pb_w ecx
    pb_w 0x10001
    jmp .vp
.no_z:
    pb_m1 0x1538, 0
.vp:
    pb_m1 0x179C, 0
    pb_inc SUBCH_3D, 0x0A00, 6
    mov eax, [rbx + OFF_AP_W]
    mov ecx, [rbx + OFF_AP_H]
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
    shl eax, 16
    shl ecx, 16
    pb_inc SUBCH_3D, 0x0C00, 2
    pb_w eax
    pb_w ecx
    pb_inc SUBCH_3D, 0x0E00, 3
    pb_w 1
    pb_w eax
    pb_w ecx
    mov r14d, [rbx + OFF_AP_CMK]
    test r14d, r14d
    jz .sten
    pb_inc SUBCH_3D, 0x0D80, 4
    mov eax, [rbx + OFF_AP_CLR]
    pb_w eax
    mov eax, [rbx + OFF_AP_CLR + 4]
    pb_w eax
    mov eax, [rbx + OFF_AP_CLR + 8]
    pb_w eax
    mov eax, [rbx + OFF_AP_CLR + 12]
    pb_w eax
    pb_m1 0x0D90, 0x3F800000
    mov eax, [rbx + OFF_AP_CST]
    and eax, 0xFF
    pb_m1 0x0DA0, eax
    xor r13d, r13d
.cl_l:
    cmp r13d, [rsp]
    jae .sten
    mov eax, r14d
    test r13d, r13d
    jz .cl_go
    and eax, 0x3C
    jz .cl_nx
.cl_go:
    mov ecx, r13d
    shl ecx, 6
    or eax, ecx
    pb_m1 0x19D0, eax
.cl_nx:
    inc r13d
    jmp .cl_l
.sten:
    xor eax, eax
    cmp dword [rbx + OFF_AP_STEN], 0
    setne al
    pb_m1 0x1380, eax
    test eax, eax
    jz .end_setup
    pb_inc SUBCH_3D, 0x1384, 7
    mov eax, [rbx + OFF_AP_SFL]
    test eax, eax
    mov ecx, 0x1E00
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AP_SZF]
    test eax, eax
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AP_SZP]
    test eax, eax
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AP_SFNC]
    test eax, eax
    mov ecx, 0x207
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AP_SREF]
    and eax, 0xFF
    pb_w eax
    mov eax, [rbx + OFF_AP_SMSK]
    test eax, eax
    mov ecx, 0xFF
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AP_SWMK]
    and eax, 0xFF
    pb_w eax
.end_setup:
    pb_inc SUBCH_3D, 0x1608, 2
    pb_w 0
    pb_w 0x20100000
    pb_m1 0x021C, 0x1111
    mov rax, r15
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc emit_pass_setup

include 'libfermi_3d_adv_p2.inc'
pic_noexec_stack

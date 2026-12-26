.dr_done:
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
    cmp dword [rbp + 16], 0     ; detile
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
.push:
    mov rsi, [rsp + 16]
    mov rdx, r15
    sub rdx, rsi
    shr rdx, 2
    mov rdi, [rsp]
    mov rcx, [rbp + 24]         ; gpu_ns*
    test rcx, rcx
    jz .as
    call PLT.fermi_push_raw
    jmp .ret
.as:
    call PLT.fermi_push_raw_async
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_3d_render_custom

pic_noexec_stack

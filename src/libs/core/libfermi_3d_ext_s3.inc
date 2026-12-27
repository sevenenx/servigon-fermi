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
    ; v5.1 2D Partial M2MF Detile if ctx->dirty_rect active!
    mov rbx, [rsp]
    mov r8d, [rbx + OFF_FC_DRECT + 0]     ; dx
    mov r9d, [rbx + OFF_FC_DRECT + 4]     ; dy
    mov r10d, [rbx + OFF_FC_DRECT + 8]    ; rw
    mov r11d, [rbx + OFF_FC_DRECT + 12]   ; rh
    test r10d, r10d
    jz .det_full
    test r11d, r11d
    jz .det_full
    shl r8d, 2                            ; dx_bytes = dx * 4
    shl r10d, 2                           ; rw_bytes = rw * 4
    mov edx, r9d
    imul rdx, rax                         ; dy * pitch
    add rdx, r8
    add rdx, [r12 + OFF_3D_FB]            ; dst_va + dy*pitch + dx*4
    jmp .det_emit
.det_full:
    xor r8d, r8d
    xor r9d, r9d
    mov r10d, eax                         ; full pitch
    mov r11d, ecx                         ; full h
    mov rdx, [r12 + OFF_3D_FB]
.det_emit:
    pb_inc SUBCH_M2MF, 0x0238, 2
    mov rdi, rdx
    shr rdi, 32
    pb_w edi
    pb_w edx
    pb_inc SUBCH_M2MF, 0x0344, 2
    pb_w r8d
    pb_w r9d
    pb_inc SUBCH_M2MF, 0x031C, 2
    pb_w r10d
    pb_w r11d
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
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_3d_render_custom

pic_noexec_stack

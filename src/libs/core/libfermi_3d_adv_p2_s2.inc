.state:
    mov eax, [rbx + OFF_AD_DFNC]
    test eax, eax
    mov ecx, 0x201
    cmovz eax, ecx
    pb_m1 0x130C, eax
    mov edx, [rbx + OFF_D_FLG]
    xor eax, eax
    test edx, 4
    setnz al
    pb_m1 0x12CC, eax
    xor eax, eax
    test edx, 8
    setnz al
    pb_m1 0x12E8, eax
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
    mov eax, [rbx + OFF_AD_BEQR]
    test eax, eax
    mov ecx, 0x8006
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AD_BEQR + 4]
    test eax, eax
    mov ecx, 0x4302
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AD_BEQR + 8]
    test eax, eax
    mov ecx, 0x4303
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AD_BEQR + 12]
    test eax, eax
    mov ecx, 0x8006
    cmovz eax, ecx
    pb_w eax
    mov eax, [rbx + OFF_AD_BEQR + 16]
    test eax, eax
    mov ecx, 0x4001
    cmovz eax, ecx
    pb_w eax
    pb_inc SUBCH_3D, 0x1358, 3
    mov eax, [rbx + OFF_AD_BEQR + 20]
    test eax, eax
    mov ecx, 0x4303
    cmovz eax, ecx
    pb_w eax
    pb_w 1
    pb_w 1
    jmp .vfmt
.no_bl:
    pb_inc SUBCH_3D, 0x135C, 2
    pb_w 0
    pb_w 0
.vfmt:
    pb_inc SUBCH_3D, 0x1160, 4
    cmp dword [rbx + OFF_AD_HVF], 0
    je .def_vf
    mov eax, [rbx + OFF_AD_VFMT]
    pb_w eax
    mov eax, [rbx + OFF_AD_VFMT + 4]
    pb_w eax
    mov eax, [rbx + OFF_AD_VFMT + 8]
    pb_w eax
    mov eax, [rbx + OFF_AD_VFMT + 12]
    pb_w eax
    jmp .vbuf
.def_vf:
    pb_w 0x38200000
    pb_w 0x38200800
    pb_w 0x38201000
    pb_w 0x38201800
.vbuf:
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
    mov r12d, [rbx + OFF_AD_PRIM]
    test r12d, r12d
    mov eax, 4
    cmovz r12d, eax             ; prim
    mov r13d, [rbx + OFF_AD_INST]
    cmp r13d, 1
    mov eax, 1
    cmovbe r13d, eax            ; ninst
    xor r14d, r14d              ; inst = 0
.inst_l:
    cmp r14d, r13d
    jae .done
    mov eax, r12d
    test r14d, r14d
    jz .vb_ok
    or eax, 0x04000000
.vb_ok:
    mov rdx, [rbx + OFF_O_IVA]
    test rdx, rdx
    jz .nonidx
    mov r8d, [rbx + OFF_O_ICNT]
    test r8d, r8d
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
    pb_m1 0x1618, eax
    pb_inc SUBCH_3D, 0x17DC, 2
    mov ecx, [rbx + OFF_AD_FIDX]
    pb_w ecx
    pb_w r8d
    pb_m1 0x1614, 0
    jmp .inst_n
.nonidx:
    pb_m1 0x1618, eax
    pb_inc SUBCH_3D, 0x0D74, 2
    mov ecx, [rbx + OFF_D_FVTX]
    pb_w ecx
    mov ecx, [rbx + OFF_D_VCNT]
    pb_w ecx
    pb_m1 0x1614, 0
.inst_n:
    inc r14d
    jmp .inst_l
.done:
    mov rax, r15
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc emit_adv_draw

pfunc fermi_adv_render
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [0]=ctx, [8]=gpu_ns*, [16]=pb
    mov [rsp], rdi              ; ctx
    mov r12, rdx                ; pass
    mov r13, rcx                ; draws
    mov r14d, r8d               ; count
    mov [rsp + 8], r9           ; gpu_ns*
    lea rax, [rdi + OFF_FC_PB]
    mov [rsp + 16], rax
    xor edx, edx                ; need_z = 0
    cmp dword [r12 + OFF_AP_Z24], 0
    jne .nz1
    test dword [r12 + OFF_AP_CMK], 3
    jnz .nz1
    xor ecx, ecx

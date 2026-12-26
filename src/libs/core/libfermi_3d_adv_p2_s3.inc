.chk_z:
    cmp ecx, r14d
    jae .do_setup
    imul rax, rcx, SZ_ADVD
    test dword [r13 + rax + OFF_D_FLG], 12
    jnz .nz1
    inc ecx
    jmp .chk_z
.nz1: mov edx, 1
.do_setup:
    mov rdi, [rsp + 16]
    mov rsi, r12
    call emit_pass_setup
    mov r15, rax
    xor ebx, ebx                ; i = 0
.dr_l:
    cmp ebx, r14d
    jae .epil
    mov rax, r15
    sub rax, [rsp + 16]
    shr rax, 2
    cmp eax, 3320
    jae .epil
    imul rax, rbx, SZ_ADVD
    lea rsi, [r13 + rax]
    mov rdi, r15
    mov edx, ebx
    call emit_adv_draw
    mov r15, rax
    inc ebx
    jmp .dr_l
.epil:
    pb_m1 0x1534, 0
    pb_m1 0x15D0, 0
    pb_m1 0x121C, 1
    pb_m1 0x1380, 0
    pb_m1 0x1538, 0
    pb_m1 0x12CC, 0
    pb_inc SUBCH_3D, 0x135C, 2
    pb_w 0
    pb_w 0
    pb_m1 0x1918, 0
    pb_m1 0x1114, 0
    mov rsi, [rsp + 16]
    mov rdx, r15
    sub rdx, rsi
    shr rdx, 2
    mov rdi, [rsp]
    mov rcx, [rsp + 8]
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
pendfunc fermi_adv_render

; int fermi_adv_detile_rt(ctx, bl_va, dst_linear_va, w, h, bpp, [rbp+16]=tile_mode)
pfunc fermi_adv_detile_rt
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 200                ; [rsp]=pb[48](192B)
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; bl_va
    mov r13, rdx                ; dst_va
    imul ecx, r9d               ; pitch = w * bpp
    mov r14d, ecx               ; pitch
    mov [rsp + 192], r8d        ; h
    mov eax, [rbp + 16]         ; tile_mode
    test eax, eax
    jnz .tm_ok
    mov edi, r8d
    call PLT.fermi_adv_tile_mode
.tm_ok:
    mov r15, rsp
    pb_m1 0x0110, 0
    pb_inc SUBCH_M2MF, 0x0204, 5
    pb_w eax                    ; tm
    lea ecx, [r14 + 63]
    and ecx, -64
    pb_w ecx                    ; bl_p
    mov ecx, [rsp + 192]
    pb_w ecx                    ; h
    pb_w 1
    pb_w 0
    pb_inc SUBCH_M2MF, 0x0318, 1
    pb_w r14d                   ; pitch
    pb_inc SUBCH_M2MF, 0x030C, 2
    mov rdx, r12
    shr rdx, 32
    pb_w edx
    pb_w r12d
    pb_inc SUBCH_M2MF, 0x0238, 2
    mov rdx, r13
    shr rdx, 32
    pb_w edx
    pb_w r13d
    pb_inc SUBCH_M2MF, 0x0344, 2
    pb_w 0
    pb_w 0
    pb_inc SUBCH_M2MF, 0x031C, 2
    pb_w r14d
    mov ecx, [rsp + 192]
    pb_w ecx
    pb_inc SUBCH_M2MF, 0x0300, 1
    pb_w 0x00100100
    mov rdx, r15
    sub rdx, rsp
    shr rdx, 2
    mov rdi, rbx
    mov rsi, rsp
    call PLT.fermi_push_raw_async
    add rsp, 200
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_adv_detile_rt

; int fermi_adv_resolve_msaa4(ctx, st, msaa_bl_va, dst_bl_va, w, h)

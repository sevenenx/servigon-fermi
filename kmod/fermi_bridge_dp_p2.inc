.no_ef:
    mov rdi, r13
    lea esi, [r14 + 0x61C10C]
    mov edx, 0x001F4001
    mov ecx, eax
    call dp_msk
    mov al, [rbp - 64]
    mov [rbp - 42], al          ; cfg[0] = bw
    mov al, [rbp - 63]
    cmp byte [rbp - 62], 0
    je .cfg1
    or al, 0x80
.cfg1:
    mov [rbp - 41], al          ; cfg[1]
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x100
    lea r8, [rbp - 42]
    mov r9d, 2
    call PLT.fermi_dp_aux_xfer
    mov qword [rbp - 48], 0     ; ls[0..5] = 0 (preserve cfg[0..1] not needed anymore)
    mov byte [rbp - 67], 1      ; phase = 1..2
.phase_loop:
    movzx eax, byte [rbp - 67]
    mov ecx, eax
    shl ecx, 24
    mov rdi, r13
    lea esi, [r14 + 0x61C10C]
    mov edx, 0x0F001000
    call dp_msk
    movzx eax, byte [rbp - 67]
    add al, 0x20                ; 0x21 (TPS1) / 0x22 (TPS2)
    mov [rbp - 51], al
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x102
    lea r8, [rbp - 51]
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
    mov byte [rbp - 66], 0      ; tries = 0..4
.try_loop:
    xor r15d, r15d              ; i = 0..nr-1
.lane_loop:
    xor eax, eax                ; adj = 0
    cmp byte [rbp - 66], 0
    jne .get_adj
    cmp byte [rbp - 67], 1
    je .have_adj
.get_adj:
    mov ecx, r15d
    shr ecx, 1
    movzx eax, byte [rbp - 48 + 4 + rcx]
    test r15d, 1
    jz .adj_lo
    shr eax, 4
.adj_lo:
    and eax, 0x0F
.have_adj:
    mov r8d, eax
    shr r8d, 2
    and r8d, 3                  ; pe
    mov r9d, eax
    and r9d, 3                  ; vs
    mov ecx, 3
    sub ecx, r8d
    cmp r9d, ecx
    cmova r9d, ecx              ; vs = min(vs, 3 - pe)
    lea rdx, [k_dpcfg]
    mov r10d, 0x16              ; dc
    xor r11d, r11d              ; pd
    xor esi, esi                ; pu
    xor ecx, ecx
.cfg_find:
    cmp [rdx + rcx], r9b
    jne .cfg_next
    cmp [rdx + rcx + 1], r8b
    jne .cfg_next
    movzx r10d, byte [rdx + rcx + 2]
    movzx r11d, byte [rdx + rcx + 3]
    movzx esi, byte [rdx + rcx + 4]
    jmp .cfg_ok
.cfg_next:
    add ecx, 5
    cmp ecx, 50
    jb .cfg_find
.cfg_ok:
    lea rax, [k_dp_lanes]
    movzx ecx, byte [rax + r15]
    shl ecx, 3                  ; sh
    mov edx, 0xFF
    shl edx, cl
    shl r10d, cl
    push rsi
    push rcx
    push r8
    push r9
    push r11
    mov rdi, r13
    lea esi, [r14 + 0x61C118]
    mov ecx, r10d
    call dp_msk
    pop r11
    pop r9
    pop r8
    pop rcx
    mov edx, 0xFF
    shl edx, cl
    shl r11d, cl
    push r8
    push r9
    mov rdi, r13
    lea esi, [r14 + 0x61C120]
    mov ecx, r11d
    call dp_msk
    pop r9
    pop r8
    pop rsi                     ; pu
    test r15d, r15d
    jz .set_pu
    mov eax, [r13 + r14 + 0x61C130]
    shr eax, 8
    and eax, 0xFF
    cmp eax, esi
    jae .pu_done
.set_pu:
    mov ecx, esi
    shl ecx, 8
    push r8
    push r9
    mov rdi, r13
    lea esi, [r14 + 0x61C130]
    mov edx, 0xFF00
    call dp_msk
    pop r9
    pop r8
.pu_done:
    mov eax, r8d
    shl eax, 3
    or eax, r9d
    mov ecx, 3
    sub ecx, r8d
    cmp r9d, ecx
    jb .no_max_vs
    or eax, 4
.no_max_vs:
    cmp r8d, 3
    jb .no_max_pe
    or eax, 0x20
.no_max_pe:
    mov [rbp - 56 + r15], al
    inc r15d
    movzx ecx, byte [rbp - 63]
    cmp r15d, ecx
    jb .lane_loop
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x103
    lea r8, [rbp - 56]
    movzx r9d, byte [rbp - 63]
    call PLT.fermi_dp_aux_xfer
    mov edi, 200
    mov eax, 500
    cmp byte [rbp - 67], 1
    cmovne edi, eax
    call PLT.__udelay
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 9
    mov ecx, 0x202
    lea r8, [rbp - 48]
    mov r9d, 6
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jnz .phase_next
    mov ecx, 1                  ; mask: 1 for phase1, 7 for phase2
    mov edx, 7
    cmp byte [rbp - 67], 1
    cmovne ecx, edx
    xor eax, eax
    movzx r8d, byte [rbp - 63]

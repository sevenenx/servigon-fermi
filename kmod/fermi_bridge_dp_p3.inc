.chk_lanes:
    mov r9d, eax
    shr r9d, 1
    movzx r10d, byte [rbp - 48 + r9]
    test eax, 1
    jz .chk_lo
    shr r10d, 4
.chk_lo:
    and r10d, ecx
    cmp r10d, ecx
    jne .try_next
    inc eax
    cmp eax, r8d
    jb .chk_lanes
    cmp byte [rbp - 67], 2
    jne .phase_ok
    test byte [rbp - 48 + 2], 1
    jz .try_next
.phase_ok:
    cmp byte [rbp - 67], 1
    jne .set_eq
    mov byte [rbp - 61], 1
    jmp .phase_next
.set_eq:
    mov byte [rbp - 68], 1
    jmp .phase_next
.try_next:
    inc byte [rbp - 66]
    cmp byte [rbp - 66], 5
    jb .try_loop
.phase_next:
    cmp byte [rbp - 67], 1
    jne .train_done
    cmp byte [rbp - 61], 0
    je .train_done
    mov byte [rbp - 67], 2
    jmp .phase_loop
.train_done:
    mov rdi, r13
    lea esi, [r14 + 0x61C10C]
    mov edx, 0x0F001000
    mov ecx, 0x00001000
    call dp_msk
    mov byte [rbp - 51], 0
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x102
    lea r8, [rbp - 51]
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
    mov al, [rbp - 63]
    mov [r12 + DP_LANES], al
    mov al, [rbp - 64]
    mov [r12 + DP_BW], al
    mov al, [rbp - 62]
    mov [r12 + DP_EF], al
    xor eax, eax
    cmp byte [rbp - 61], 0
    je .set_tr
    cmp byte [rbp - 68], 0
    setne al
.set_tr:
    mov [r12 + DP_TRAINED], eax
    lea r8, [str_fail]
    lea rcx, [str_ok]
    test eax, eax
    cmovnz r8, rcx
    lea rax, [str_162g]
    lea rcx, [str_27g]
    cmp byte [rbp - 64], 0x06
    cmova rax, rcx
    sub rsp, 16                 ; 7th arg (rate str) on stack, keep 16B align
    mov [rsp], rax
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_dp_train]
    movzx edx, byte [r12 + DP_PORT_IDX]
    inc edx
    movzx ecx, byte [r12 + DP_SOR_IDX]
    movzx r9d, byte [rbp - 63]
    xor eax, eax
    call PLT._dev_info
    add rsp, 16
    xor eax, eax
    mov ecx, -EIO
    cmp dword [r12 + DP_TRAINED], 0
    cmove eax, ecx
    jmp .done
.ret0:
    xor eax, eax
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_train_link

kmod_noexec_stack

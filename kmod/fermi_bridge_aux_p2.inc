.len_set:
    or eax, ecx
    mov [rbp - 80], eax         ; ctrl
    and r14d, 0xFFFFF
    mov [r12 + r15 + 0xE4E0], r14d
    mov r14d, -ETIMEDOUT        ; rc
    xor ebx, ebx                ; r = 0..15
.retry:
    mov eax, [rbp - 80]
    mov edx, eax
    or edx, 0x80000000
    mov [r12 + r15 + 0xE4E4], edx
    mov [r12 + r15 + 0xE4E4], eax
    test ebx, ebx
    jz .kick
    mov edi, 400
    call PLT.__udelay
.kick:
    mov eax, [rbp - 80]
    or eax, 0x00010000
    mov [r12 + r15 + 0xE4E4], eax
    mov ecx, 1000
.wait_tx:
    test dword [r12 + r15 + 0xE4E4], 0x00010000
    jz .tx_done
    push rcx
    mov edi, 2
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .wait_tx
.tx_done:
    mov eax, [r12 + r15 + 0xE4E8]
    mov [r12 + r15 + 0xE4E8], eax
    test eax, 0x000F0F00
    jnz .chk_defer
    xor r14d, r14d
    jmp .done_retry
.chk_defer:
    mov edx, eax
    and edx, 0x000F0000
    cmp edx, 0x00020000
    je .next_r
    cmp edx, 0x00080000
    je .next_r
    test eax, 0x100
    jnz .next_r
    mov r14d, -EIO
    jmp .done_retry
.next_r:
    inc ebx
    cmp ebx, 16
    jb .retry
.done_retry:
    test r14d, r14d
    jnz .finish
    test r13d, 1
    jz .finish
    mov rdi, [rbp - 72]
    test rdi, rdi
    jz .finish
    mov ecx, [rbp - 64]
    test ecx, ecx
    jz .finish
    mov eax, [r12 + r15 + 0xE4D0]
    mov [rbp - 56], eax
    mov eax, [r12 + r15 + 0xE4D4]
    mov [rbp - 52], eax
    mov eax, [r12 + r15 + 0xE4D8]
    mov [rbp - 48], eax
    mov eax, [r12 + r15 + 0xE4DC]
    mov [rbp - 44], eax
    lea rsi, [rbp - 56]
    rep movsb
.finish:
    and dword [r12 + r15 + 0xE4E4], not 0x00310000
    mov eax, r14d
.out:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_aux_xfer

kmod_noexec_stack

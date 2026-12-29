.tu_next:
    dec r14d
    cmp r14d, 32
    jae .tu_loop
    ; wm = clamp(((100000-ratio)*btu*ratio/100000)/100000 + 6, 6, 63)
    mov eax, 6
    mov rcx, [rbp - 48]
    cmp rcx, 100000
    jae .wm_ok
    mov eax, 100000
    sub rax, rcx
    mov ecx, [rbp - 60]
    imul rax, rcx
    imul rax, [rbp - 48]
    mov rcx, 100000
    xor edx, edx
    div rcx
    xor edx, edx
    div rcx
    add eax, 6
    cmp eax, 6
    mov ecx, 6
    cmovb eax, ecx
    cmp eax, 63
    mov ecx, 63
    cmova eax, ecx
.wm_ok:
    mov r14d, eax               ; wm
    ; hbl / hs
    mov eax, [r13 + EM_HTOTAL]
    mov ecx, [r13 + EM_HACTIVE]
    sub eax, ecx
    mov edx, 80
    cmp [r13 + EM_HTOTAL], ecx
    cmovbe eax, edx
    sub eax, 7
    mov edx, 1
    cmovbe eax, edx
    mov ecx, [rbp - 52]
    imul rax, rcx
    mov ecx, [r13 + EM_PCLK_KHZ]
    xor edx, edx
    div rcx
    mov r15d, eax               ; hs
    mov eax, 12
    movzx ecx, byte [r12 + DP_LANES]
    xor edx, edx
    div ecx
    movzx edx, byte [r12 + DP_EF]
    lea edx, [rdx*2 + rdx]
    add eax, edx
    cmp r15d, eax
    ja .hs_sub
    mov r15d, 1
    jmp .hs_ok
.hs_sub:
    sub r15d, eax
.hs_ok:
    ; vbl / vs
    mov eax, [r13 + EM_VACTIVE]
    sub eax, 25
    mov edx, 1
    cmovbe eax, edx
    mov ecx, [rbp - 52]
    imul rax, rcx
    mov ecx, [r13 + EM_PCLK_KHZ]
    xor edx, edx
    div rcx
    mov r8d, eax                ; vs
    mov eax, 36
    movzx ecx, byte [r12 + DP_LANES]
    xor edx, edx
    div ecx
    add eax, 4
    cmp r8d, eax
    ja .vs_sub
    mov r8d, 1
    jmp .vs_ok
.vs_sub:
    sub r8d, eax
.vs_ok:
    mov [rbp - 80], r8d         ; save vs across sor_msk calls
    mov r10d, [rbp - 76]        ; soff
    mov ecx, [rbp - 60]
    shl ecx, 2
    mov rdi, rbx
    lea esi, [r10 + 0x61C10C]
    mov edx, 0x000001FC
    call sor_msk
    mov ecx, [rbp - 72]
    shl ecx, 24
    mov eax, [rbp - 68]
    shl eax, 16
    or ecx, eax
    mov eax, [rbp - 64]
    shl eax, 8
    or ecx, eax
    or ecx, r14d
    mov r10d, [rbp - 76]
    mov rdi, rbx
    lea esi, [r10 + 0x61C128]
    mov edx, 0x010F7F3F
    call sor_msk
    mov r10d, [rbp - 76]
    mov rdi, rbx
    lea esi, [r10 + 0x61C1E8]
    mov edx, 0xFFFF
    mov ecx, r15d
    call sor_msk
    mov r10d, [rbp - 76]
    mov rdi, rbx
    lea esi, [r10 + 0x61C1EC]
    mov edx, 0xFFFFFF
    mov ecx, [rbp - 80]
    call sor_msk
    jmp .clock
.try_tmds:
    cmp dword [r12 + DP_SINK_TYPE], FERMI_SINK_TMDS
    jne .clock
    mov r10d, [rbp - 76]
    mov rdi, rbx
    lea esi, [r10 + 0x614300]
    mov edx, 0x03030000
    xor ecx, ecx
    call sor_msk
    mov r10d, [rbp - 76]
    mov dword [rbx + r10 + 0x61C00C], 0x01000300
    mov dword [rbx + r10 + 0x61C014], 0x00020000
.clock:
    mov r10d, [rbp - 76]
    mov rdi, rbx
    lea esi, [r10 + 0x614300]
    mov edx, 0x00000707
    xor ecx, ecx
    call sor_msk
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_setup_sor

; void fermi_dp_sor_power(struct fermi_dev *d, u8 sor_idx, int on)
kfunc fermi_dp_sor_power
    push rbx
    push r12
    push r13
    test rdi, rdi
    jz .out
    mov rbx, [rdi + FDEV_BAR0]
    test rbx, rbx
    jz .out
    movzx r12d, sil
    cmp r12d, 1
    jb .out
    cmp r12d, 3
    ja .out
    shl r12d, 11
    mov r13d, edx
    mov ecx, 200
.w1:
    test dword [rbx + r12 + 0x61C004], 0x80000000
    jz .go
    push rcx
    mov edi, 50
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .w1
.go:
    mov eax, [rbx + r12 + 0x61C004]
    and eax, not 0x80000001
    or eax, 0x80000000
    test r13d, r13d
    setnz dl
    movzx edx, dl
    or eax, edx
    mov [rbx + r12 + 0x61C004], eax
    mov ecx, 200

pfunc fermi_prime_present_xrgb
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    cmp dword [rsi + OFF_PM_RDY], 0
    je .e1
    test rcx, rcx
    jz .e1
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx                ; src_fb_va
    mov r14, rcx                ; dst_xrgb
    cmp dword [r12 + OFF_PM_TGTT], 0
    je .p565
    mov r15d, [r12 + OFF_PM_CUR]
    cmp dword [r12 + OFF_PM_PND], 0
    jne .tg_pipe
    mov eax, r15d
    shl rax, 5
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, [r12 + OFF_PM_GTT + rax + GTT_VA]
    xor r8d, r8d
    call launch_pack
    test eax, eax
    jnz .e2
    mov eax, r15d
    shl rax, 5
    mov rdi, r14
    mov rsi, [r12 + OFF_PM_GTT + rax + GTT_CPU]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call copy_swiz_rows
    xor dword [r12 + OFF_PM_CUR], 1
    mov dword [r12 + OFF_PM_PND], 1
    xor eax, eax
    jmp .ret
.tg_pipe:
    mov eax, r15d
    shl rax, 5
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, [r12 + OFF_PM_GTT + rax + GTT_VA]
    mov r8d, 1
    call launch_pack
    test eax, eax
    jnz .e2
    mov rdi, rbx
    call PLT.fermi_flush_tx
    mov eax, r15d
    xor eax, 1
    shl rax, 5
    mov rdi, r14
    mov rsi, [r12 + OFF_PM_GTT + rax + GTT_CPU]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call copy_swiz_rows
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor dword [r12 + OFF_PM_CUR], 1
    xor eax, eax
    jmp .ret
.p565:
    mov eax, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_H]
    cmp dword [r12 + OFF_PM_S2X], 0
    je .bs1
    shr eax, 1
    shr ecx, 1
.bs1:
    imul rax, rcx
    shl rax, 1
    mov r15, rax                ; bsz
    mov eax, [r12 + OFF_PM_CUR]
    cmp dword [r12 + OFF_PM_PND], 0
    jne .p565_pipe
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, [r12 + OFF_PM_PKVA + rax*8]
    xor r8d, r8d
    call launch_pack
    test eax, eax
    jnz .e2
    mov eax, [r12 + OFF_PM_CUR]
    mov rdi, rbx
    mov rsi, [r12 + OFF_PM_PKVA + rax*8]
    mov rdx, [r12 + OFF_PM_TMP]
    mov rcx, r15
    call PLT.fermi_read
    test eax, eax
    jnz .e3
    xor dword [r12 + OFF_PM_CUR], 1
    mov dword [r12 + OFF_PM_PND], 1
    jmp .unp
.p565_pipe:
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, [r12 + OFF_PM_PKVA + rax*8]
    mov r8d, 1
    call launch_pack
    test eax, eax
    jnz .e2
    mov eax, [r12 + OFF_PM_CUR]
    xor eax, 1
    mov rdi, rbx
    mov rsi, [r12 + OFF_PM_PKVA + rax*8]
    mov rdx, [r12 + OFF_PM_TMP]
    mov rcx, r15
    call PLT.fermi_read
    test eax, eax
    jnz .e3
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor dword [r12 + OFF_PM_CUR], 1
.unp:
    cmp dword [r12 + OFF_PM_S2X], 0
    je .u1
    mov rdi, r14
    mov rsi, [r12 + OFF_PM_TMP]
    mov edx, [r12 + OFF_PM_W]
    mov ecx, [r12 + OFF_PM_H]
    call unpack_2x2
    xor eax, eax
    jmp .ret
.u1:
    mov rdi, r14
    mov rsi, [r12 + OFF_PM_TMP]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call unpack_1x1
    xor eax, eax
    jmp .ret
.e3: mov eax, -3
    jmp .ret
.e2: mov eax, -2
    jmp .ret
.e1: mov eax, -1
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_prime_present_xrgb


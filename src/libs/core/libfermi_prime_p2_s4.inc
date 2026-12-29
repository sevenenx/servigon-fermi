pfunc fermi_prime_submit_async
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    cmp dword [rsi + OFF_PM_RDY], 0
    je .e1
    mov rbx, rsi
    mov eax, [rbx + OFF_PM_CUR]
    cmp dword [rbx + OFF_PM_TGTT], 0
    je .p5
    shl rax, 5
    mov rcx, [rbx + OFF_PM_GTT + rax + GTT_VA]
    jmp .go
.p5: mov rcx, [rbx + OFF_PM_PKVA + rax*8]
.go: mov r8d, 1
    call launch_pack
    test eax, eax
    jnz .e2
    xor dword [rbx + OFF_PM_CUR], 1
    mov dword [rbx + OFF_PM_PND], 1
    xor eax, eax
    jmp .ret
.e2: mov eax, -2
    jmp .ret
.e1: mov eax, -1
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc fermi_prime_submit_async

pfunc fermi_prime_read_prev_xrgb
    push rbx
    push r12
    push r13
    sub rsp, 8
    test rdi, rdi
    jz .z
    test rsi, rsi
    jz .z
    cmp dword [rsi + OFF_PM_RDY], 0
    je .z
    cmp dword [rsi + OFF_PM_PND], 0
    je .z
    test rdx, rdx
    jz .z
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    jnz .e1
    mov eax, [r12 + OFF_PM_CUR]
    xor eax, 1
    cmp dword [r12 + OFF_PM_TGTT], 0
    je .p5
    shl rax, 5
    mov rdi, r13
    mov rsi, [r12 + OFF_PM_GTT + rax + GTT_CPU]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call copy_swiz_rows
    xor eax, eax
    jmp .ret
.p5:
    mov rcx, [r12 + OFF_PM_PKVA + rax*8]
    mov eax, [r12 + OFF_PM_RTW]
    mov edx, [r12 + OFF_PM_H]
    cmp dword [r12 + OFF_PM_S2X], 0
    je .b1
    shr eax, 1
    shr edx, 1
.b1: imul rax, rdx
    shl rax, 1
    mov rdi, rbx
    mov rsi, rcx
    mov rdx, [r12 + OFF_PM_TMP]
    mov rcx, rax
    call PLT.fermi_read
    test eax, eax
    jnz .e2
    cmp dword [r12 + OFF_PM_S2X], 0
    je .u1
    mov rdi, r13
    mov rsi, [r12 + OFF_PM_TMP]
    mov edx, [r12 + OFF_PM_W]
    mov ecx, [r12 + OFF_PM_H]
    call unpack_2x2
    xor eax, eax
    jmp .ret
.u1:
    mov rdi, r13
    mov rsi, [r12 + OFF_PM_TMP]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call unpack_1x1
.z: xor eax, eax
    jmp .ret
.e2: mov eax, -2
    jmp .ret
.e1: mov eax, -1
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_prime_read_prev_xrgb

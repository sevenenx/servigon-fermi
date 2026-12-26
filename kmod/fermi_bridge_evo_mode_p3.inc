.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_modeset

; void fermi_evo_disable_head(d, head, sor_idx)
kfunc fermi_evo_disable_head
    push rbx
    push r12
    push r13
    sub rsp, 40                 ; pb[8]=32B + 8B
    test rdi, rdi
    jz .done
    cmp dword [rdi + FDEV_EVO_RDY], 0
    je .done
    movzx r12d, sil
    cmp r12d, FERMI_HEADS
    jae .done
    mov rbx, rdi
    movzx r13d, dl
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    xor ecx, ecx
    cmp r13d, 1
    jb .no_sor
    cmp r13d, 3
    ja .no_sor
    mov eax, r13d
    shl eax, 6
    add eax, 0x0600 + (1 shl 18)
    mov [rsp], eax
    mov dword [rsp + 4], 0
    mov ecx, 2
.no_sor:
    mov eax, r12d
    shl eax, 10
    add eax, 0x0874 + (1 shl 18)
    mov [rsp + rcx*4], eax
    mov dword [rsp + rcx*4 + 4], 0
    mov dword [rsp + rcx*4 + 8], (1 shl 18) or 0x0080
    mov dword [rsp + rcx*4 + 12], 0
    add ecx, 4
    sub rsp, 16
    mov [rsp], r13
    mov rdi, rbx
    lea rsi, [rsp + 16]
    mov edx, ecx
    mov ecx, r12d
    xor r8d, r8d
    xor r9d, r9d
    call evo_push_kick
    add rsp, 16
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
.done:
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_disable_head

; void fermi_evo_fini(struct fermi_dev *d)
kfunc fermi_evo_fini
    push rbx
    test rdi, rdi
    jz .out
    mov rbx, rdi
    call PLT.fermi_vram_fini
    cmp dword [rbx + FDEV_EVO_RDY], 0
    je .out
    mov rdi, rbx
    xor esi, esi
    mov edx, 2
    call fermi_evo_disable_head
    mov rdi, rbx
    mov esi, 1
    mov edx, 3
    call fermi_evo_disable_head
    mov rax, [rbx + FDEV_BAR0]
    and dword [rax + 0x610200], not 0x13
    mov dword [rbx + FDEV_EVO_RDY], 0
.out:
    pop rbx
    kret
kendfunc fermi_evo_fini

kmod_noexec_stack

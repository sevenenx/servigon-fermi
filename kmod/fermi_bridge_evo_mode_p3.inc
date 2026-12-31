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

; void fermi_evo_flip_nl(rdi=fdev, esi=head, rdx=fb_phys)
; Caller holds FDEV_DISP_LOCK! Emits 4-dword VBlank-interlocked EVO page flip!
kfunc fermi_evo_flip_nl
    push rbx
    push r12
    push r13
    sub rsp, 24                 ; [rsp]=pb[4](16B)
    mov rbx, rdi
    cmp dword [rbx + FDEV_EVO_RDY], 0
    je .done
    movzx r12d, sil
    cmp r12d, FERMI_HEADS
    jae .done
    mov r13, rdx                ; fb_phys
    mov r8, [rbx + FDEV_BAR0]
    mov eax, [rbx + FDEV_EVO_PUT]
    shl eax, 2
    mov ecx, 200
.wait_get:
    cmp [r8 + 0x640004], eax
    je .got_get
    push rax
    push rcx
    mov edi, 80
    mov esi, 150
    mov edx, K_TASK_UNINT
    call PLT.usleep_range_state
    pop rcx
    pop rax
    mov r8, [rbx + FDEV_BAR0]
    dec ecx
    jnz .wait_get
.got_get:
    mov eax, [rbx + FDEV_EVO_PUT]
    lea ecx, [rax + 6]
    cmp ecx, 1000
    jb .wr_pb
    mov rdi, rbx
    lea rsi, [rax*4 + FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF]
    mov edx, 0x20000000
    call PLT.fermi_vram_wr32
    mov dword [rbx + FDEV_EVO_PUT], 0
.wr_pb:
    mov eax, r12d
    shl eax, 10
    add eax, 0x0860 + (1 shl 18) ; NV507D_HEAD_SET_OFFSET
    mov [rsp + 0], eax
    mov rax, r13
    shr rax, 8
    mov [rsp + 4], eax
    mov dword [rsp + 8], (1 shl 18) or 0x0080 ; NV507D_UPDATE (VBlank interlocked!)
    mov dword [rsp + 12], 0
    mov eax, [rbx + FDEV_EVO_PUT]
    lea rsi, [rax*4 + FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF]
    mov rdi, rbx
    mov rdx, rsp
    mov ecx, 16
    call PLT.fermi_vram_copy_in
    add dword [rbx + FDEV_EVO_PUT], 4
    mov rdi, rbx
    call PLT.fermi_vram_flush
    mov r8, [rbx + FDEV_BAR0]
    mov eax, [rbx + FDEV_EVO_PUT]
    shl eax, 2
    mov [r8 + 0x640000], eax
.done:
    add rsp, 24
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_flip_nl

kmod_noexec_stack

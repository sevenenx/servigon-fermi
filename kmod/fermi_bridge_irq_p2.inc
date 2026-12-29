.rearm:
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    je .wake_done
    mov r8, [rbx + FDEV_BAR0]
    mov eax, [rbx + FDEV_IRQ_MODE]
    test eax, eax
    mov ecx, 3
    cmovz eax, ecx
    mov ecx, eax
    and ecx, 1
    mov [r8 + NV_PMC_INTR_EN_0], ecx
    shr eax, 1
    and eax, 1
    mov [r8 + NV_PMC_INTR_EN_1], eax
    mov byte [r8 + NV_XVE_MSI_REARM], 0xFF
.wake_done:
    lea rdi, [rbx + FDEV_IRQ_WQ]
    mov esi, (K_TASK_INT or K_TASK_UNINT) ; TASK_NORMAL: wakes both IRQ & DMA fence waiters!
    xor edx, edx
    xor ecx, ecx
    call PLT.__wake_up
    mov eax, 1                  ; IRQ_HANDLED
    jmp .ret
.none:
    xor eax, eax                ; IRQ_NONE
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_bridge_isr

kmod_noexec_stack

.ret:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_irq_read

; __poll_t fermi_irq_poll(struct file *filp, poll_table *wait)
kfunc fermi_irq_poll
    push rbx
    mov rbx, [rdi + OFF_FILE_PRIV]
    test rsi, rsi
    jz .chk
    mov rax, [rsi + OFF_POLL_QPROC]
    test rax, rax
    jz .chk
    mov rdx, rsi
    mov rcx, [rbx + FCTX_FDEV]
    lea rsi, [rcx + FDEV_IRQ_WQ]
    call PLT.__x86_indirect_thunk_rax
.chk:
    mov rcx, [rbx + FCTX_FDEV]
    mov rax, [rcx + FDEV_IRQ_CNT]
    xor edx, edx
    cmp rax, [rbx + FCTX_SEEN_IRQ]
    mov ecx, K_EPOLLIN or K_EPOLLRDNORM
    cmova edx, ecx
    mov eax, edx
    pop rbx
    kret
kendfunc fermi_irq_poll

kmod_noexec_stack

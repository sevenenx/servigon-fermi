kfunc fermi_vram_copy_in
    push rbx
    sub rsp, 16
    mov rbx, rdi
    mov rax, [rdi + FDEV_BAR0]
    mov r9d, [rax + NV_PBUS_BAR0_WIN]
    mov [rsp], r9d
    mov [rsp + 4], r9d
    mov r8d, ecx
    mov rcx, rdx
    mov rdx, rsi
    mov rsi, rsp
    call fermi_pramin_write_span
    mov rax, [rbx + FDEV_BAR0]
    mov r9d, [rsp + 4]
    mov [rax + NV_PBUS_BAR0_WIN], r9d
    add rsp, 16
    pop rbx
    kret
kendfunc fermi_vram_copy_in

kmod_noexec_stack

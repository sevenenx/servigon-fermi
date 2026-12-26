.rows_done:
    mov rax, [rbx + FDEV_BAR0]
    mov ecx, [rbp - 76]
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    cmp dword [rbp - 88], 0
    je .unlock
    mov rdi, rbx
    call PLT.fermi_vram_flush
.unlock:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
.exit:
    lea rsp, [rbp - 40]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_upload_fb
kmod_noexec_stack

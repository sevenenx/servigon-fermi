.core_ok:
    mov dword [rbx + FDEV_EVO_PUT], 0
    mov dword [rbx + FDEV_EVO_RDY], 1
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
    jmp .ret
.eio:
    mov eax, -EIO
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_init

kmod_noexec_stack

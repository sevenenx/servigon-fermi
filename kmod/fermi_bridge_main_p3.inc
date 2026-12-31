.enodev:
    mov eax, -ENODEV
    jmp .ret
.enomem:
    mov eax, -ENOMEM
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_probe

klfunc fermi_remove
    push rbx
    push r12
    mov r12, rdi
    mov rbx, [r12 + OFF_PCI_DEV_DEV + OFF_DEV_DRVDATA]
    test rbx, rbx
    jz .done
    mov qword [g_fdev], 0
    mov rdi, r12
    call PLT.fermi_rpm_remove_fini
    mov rdi, rbx
    call PLT.fermi_kms_fini
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_bridge_irq_set
    mov rdi, [rbx + FDEV_CLS]
    mov esi, [rbx + FDEV_DEVT]
    call PLT.device_destroy
    mov rdi, [rbx + FDEV_CLS]
    call PLT.class_destroy
    lea rdi, [rbx + FDEV_CDEV]
    call PLT.cdev_del
    mov edi, [rbx + FDEV_DEVT]
    mov esi, 1
    call PLT.unregister_chrdev_region
    cmp dword [rbx + FDEV_MSI_EN], 0
    je .unmap
    mov edi, [rbx + FDEV_IRQ_NUM]
    mov rsi, rbx
    call PLT.free_irq
    mov rdi, r12
    call PLT.pci_free_irq_vectors
.unmap:
    mov rdi, rbx
    mov rsi, r12
    call PLT.fermi_r0_res_fini
    mov rdi, r12
    mov rsi, [rbx + FDEV_BAR0]
    call PLT.pci_iounmap
    mov rdi, r12
    call PLT.pci_disable_device
    mov rdi, rbx
    call PLT.kfree
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_remove

klfunc fermi_pm_resume
    mov rdi, [rdi + OFF_DEV_DRVDATA]
    test rdi, rdi
    jz .ok
    call PLT.fermi_kms_resume
.ok:
    xor eax, eax
    kret
kendfunc fermi_pm_resume

section '.init.text' executable align 16
kfunc init_module
    lea rdi, [fermi_pci_drv]
    lea rsi, [__this_module]
    lea rdx, [str_drv_name]
    call PLT.__pci_register_driver
    kret
kendfunc init_module

section '.exit.text' executable align 16
kfunc cleanup_module
    lea rdi, [fermi_pci_drv]
    call PLT.pci_unregister_driver
    kret
kendfunc cleanup_module

kmod_noexec_stack

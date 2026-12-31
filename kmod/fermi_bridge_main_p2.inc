klfunc fermi_probe
    push rbx
    push r12
    push r13
    mov r12, rdi                ; pdev
    mov rax, [r12 + OFF_PCI_BUS]
    mov rcx, [rax + OFF_BUS_SYSDATA]
    cmp dword [rcx + OFF_SYSDATA_DOMAIN], 0
    jne .enodev
    cmp byte [rax + OFF_BUS_NUMBER], 1
    jne .enodev
    cmp dword [r12 + OFF_PCI_DEVFN], 0
    jne .enodev
    mov edi, SZ_FERMI_DEV
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov rbx, rax                ; fdev
    mov [rbx + FDEV_PDEV], r12
    lea rdi, [rbx + FDEV_GTT_LOCK]
    call PLT.mutex_init_generic
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_init_generic
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [str_wq_name]
    lea rdx, [irq_wq_key]
    call PLT.__init_waitqueue_head
    mov rdi, r12
    call PLT.pci_enable_device
    test eax, eax
    jnz .err_free
    mov rdi, r12
    call PLT.pci_set_master
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    mov rsi, (1 shl 40) - 1
    call PLT.dma_set_mask
    test eax, eax
    jnz .err_dis
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    mov rsi, (1 shl 40) - 1
    call PLT.dma_set_coherent_mask
    test eax, eax
    jnz .err_dis
    mov rdi, r12
    xor esi, esi
    xor edx, edx
    mov ecx, 0x800000
    call PLT.pci_iomap_range
    test rax, rax
    jz .err_bar0
    mov [rbx + FDEV_BAR0], rax
    mov rdi, rbx
    mov rsi, r12
    call PLT.fermi_r0_res_init
    test eax, eax
    jnz .do_unmap_err
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_bridge_irq_set
    mov rdi, r12
    mov esi, 1
    mov edx, 1
    mov ecx, K_PCI_IRQ_MSI
    call PLT.pci_alloc_irq_vectors
    cmp eax, 1
    jne .chrdev
    mov rdi, r12
    xor esi, esi
    call PLT.pci_irq_vector
    mov [rbx + FDEV_IRQ_NUM], eax
    mov edi, eax
    lea rsi, [fermi_bridge_isr]
    xor edx, edx
    xor ecx, ecx
    lea r8, [str_drv_name]
    mov r9, rbx
    call PLT.request_threaded_irq
    test eax, eax
    jnz .free_msi
    mov dword [rbx + FDEV_MSI_EN], 1
    mov rdi, rbx
    mov esi, 1
    xor edx, edx
    call PLT.fermi_bridge_irq_set
    jmp .chrdev
.free_msi:
    mov rdi, r12
    call PLT.pci_free_irq_vectors
.chrdev:
    lea rdi, [rbx + FDEV_DEVT]
    xor esi, esi
    mov edx, 1
    lea rcx, [str_drv_name]
    call PLT.alloc_chrdev_region
    test eax, eax
    jnz .err_irq
    lea rdi, [rbx + FDEV_CDEV]
    lea rsi, [fermi_fops]
    call PLT.cdev_init
    lea rax, [__this_module]
    mov [rbx + FDEV_CDEV + OFF_CDEV_OWNER], rax
    lea rdi, [rbx + FDEV_CDEV]
    mov esi, [rbx + FDEV_DEVT]
    mov edx, 1
    call PLT.cdev_add
    test eax, eax
    jnz .err_chr
    lea rdi, [str_drv_name]
    call PLT.class_create
    cmp rax, -4096
    ja .err_cdev
    mov [rbx + FDEV_CLS], rax
    mov rdi, rax
    lea rsi, [r12 + OFF_PCI_DEV_DEV]
    mov edx, [rbx + FDEV_DEVT]
    xor ecx, ecx
    lea r8, [str_dev_node]
    xor eax, eax
    call PLT.device_create
    cmp rax, -4096
    ja .err_cls
    mov [rbx + FDEV_DEVNODE], rax
    mov [r12 + OFF_PCI_DEV_DEV + OFF_DEV_DRVDATA], rbx
    mov [g_fdev], rbx
    mov rdi, rbx
    call PLT.fermi_kms_init
    test eax, eax
    jz .log_rdy
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    lea rsi, [str_kms_skip]
    xor eax, eax
    call PLT._dev_warn
.log_rdy:
    mov rdi, r12
    call PLT.fermi_rpm_probe_init
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    lea rsi, [str_ready]
    mov edx, [rbx + FDEV_KMS_ACTIVE]
    mov ecx, [rbx + FDEV_EVO_RDY]
    mov r8d, [rbx + FDEV_MSI_EN]
    mov r9d, [rbx + FDEV_IRQ_NUM]
    xor eax, eax
    call PLT._dev_info
    xor eax, eax
    jmp .ret
.err_cls:
    mov r13d, eax
    mov rdi, [rbx + FDEV_CLS]
    call PLT.class_destroy
    jmp .do_cdev_del
.err_cdev:
    mov r13d, eax
.do_cdev_del:
    lea rdi, [rbx + FDEV_CDEV]
    call PLT.cdev_del
    jmp .do_unchr
.err_chr:
    mov r13d, eax
.do_unchr:
    mov edi, [rbx + FDEV_DEVT]
    mov esi, 1
    call PLT.unregister_chrdev_region
    jmp .do_irq
.err_irq:
    mov r13d, eax
.do_irq:
    cmp dword [rbx + FDEV_MSI_EN], 0
    je .do_unmap
    mov edi, [rbx + FDEV_IRQ_NUM]
    mov rsi, rbx
    call PLT.free_irq
    mov rdi, r12
    call PLT.pci_free_irq_vectors
.do_unmap:
    mov rdi, rbx
    mov rsi, r12
    call PLT.fermi_r0_res_fini
.do_unmap_err:
    mov rdi, r12
    mov rsi, [rbx + FDEV_BAR0]
    call PLT.pci_iounmap
    mov eax, r13d
    jmp .err_dis
.err_bar0:
    mov eax, -ENOMEM
.err_dis:
    mov r13d, eax
    mov rdi, r12
    call PLT.pci_disable_device
    mov eax, r13d
.err_free:
    mov r13d, eax
    mov rdi, rbx
    call PLT.kfree
    mov eax, r13d
    jmp .ret

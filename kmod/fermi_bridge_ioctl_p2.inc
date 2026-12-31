    mov [rsp + UINFO_MSI_EN], eax
    mov eax, [rbx + FDEV_IRQ_NUM]
    mov [rsp + UINFO_IRQ_NUM], eax
    mov rax, [rbx + FDEV_IRQ_CNT]
    mov [rsp + UINFO_IRQ_CNT], rax
    lea rdi, [rbx + FDEV_GTT_LOCK]
    call PLT.mutex_lock
    mov rax, [rbx + FDEV_GTT_USED]
    mov [rsp + UINFO_GTT_USED], rax
    mov eax, [rbx + FDEV_ACT_BUFS]
    mov [rsp + UINFO_ACT_BUFS], eax
    lea rdi, [rbx + FDEV_GTT_LOCK]
    call PLT.mutex_unlock
    mov qword [rsp + UINFO_GTT_MAX], FERMI_BRIDGE_MAX_GTT
    mov word [rsp + 96], 0
    mov rdi, [rbx + FDEV_PDEV]
    mov esi, K_PCI_EXP_LNKSTA
    lea rdx, [rsp + 96]
    call PLT.pcie_capability_read_word
    movzx eax, word [rsp + 96]
    and eax, K_PCI_EXP_CLS
    mov [rsp + UINFO_PCIE_GEN], eax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_INFO
    call PLT._copy_to_user
    xor ecx, ecx
    mov rdx, -EFAULT
    test rax, rax
    cmovnz rcx, rdx
    mov rax, rcx
    add rsp, 104
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_info

klfunc fermi_ioctl
    push rbx
    sub rsp, 16
    mov rbx, [rdi + OFF_FILE_PRIV]
    mov rdi, rbx
    mov rax, rdx                ; arg
    cmp esi, FERMI_IOC_INFO
    je .ioc_info
    cmp esi, FERMI_IOC_ALLOC_DMA
    je .ioc_alloc
    cmp esi, FERMI_IOC_GET_PAGES
    je .ioc_pages
    cmp esi, FERMI_IOC_FREE_DMA
    je .ioc_free
    cmp esi, FERMI_IOC_EXPORT_DMABUF
    je .ioc_export
    cmp esi, FERMI_IOC_IRQ_CTL
    je .ioc_irq_ctl
    cmp esi, FERMI_IOC_WAIT_IRQ
    je .ioc_wait
    cmp esi, FERMI_IOC_PRAMIN_OP
    je .ioc_pramin
    cmp esi, FERMI_IOC_PM_CTL
    je .ioc_pm
    cmp esi, FERMI_IOC_SUBMIT
    je .ioc_submit
    cmp esi, FERMI_IOC_USERPTR_DMA
    je .ioc_uptr
    cmp esi, FERMI_IOC_FENCE_WAIT
    je .ioc_fence
    cmp esi, FERMI_IOC_VRAM_ALLOC
    je .ioc_valloc
    cmp esi, FERMI_IOC_VRAM_FREE
    je .ioc_vfree
    cmp esi, FERMI_IOC_GPU_STAT
    je .ioc_stat
    cmp esi, FERMI_IOC_TELEM_V1
    je .ioc_telem
    mov rax, -ENOTTY
    jmp .ret
.ioc_info:
    mov rdi, [rbx + FCTX_FDEV]
    mov rsi, rax
    call fermi_ioctl_info
    jmp .ret
.ioc_alloc:
    mov rsi, rax
    call PLT.fermi_dma_ioctl_alloc
    jmp .ret
.ioc_pages:
    mov rsi, rax
    call PLT.fermi_dma_ioctl_pages
    jmp .ret
.ioc_free:
    mov rsi, rax
    call PLT.fermi_dma_ioctl_free
    jmp .ret
.ioc_export:
    mov rsi, rax
    call PLT.fermi_dmabuf_ioctl_export
    jmp .ret
.ioc_irq_ctl:
    mov [rsp + 8], rax
    mov edi, 21                 ; CAP_SYS_ADMIN required for raw global IRQ_CTL!
    call PLT.capable
    test al, al
    jz .eperm
    mov rdi, rsp
    mov rsi, [rsp + 8]
    mov edx, SZ_UAPI_IRQ_CTL
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, [rbx + FCTX_FDEV]
    cmp dword [rsp + UICTL_ENABLE], 0
    jne .irq_set
    cmp dword [rdi + FDEV_CLIENTS], 1
    ja .ebusy                   ; never disarm MSI while other clients or HW VBlank active!
    cmp dword [rdi + FDEV_VBL_MASK], 0
    jne .ebusy
.irq_set:
    xor esi, esi
    cmp dword [rsp + UICTL_ENABLE], 0
    setne sil
    mov [rbx + FCTX_ARMED], esi
    mov edx, [rsp + UICTL_MASK]
    call PLT.fermi_bridge_irq_set
    movsxd rax, eax
    jmp .ret
.ioc_wait:
    mov rsi, rax
    call PLT.fermi_ioctl_wait_irq
    jmp .ret
.ioc_pramin:
    mov rdi, [rbx + FCTX_FDEV]
    mov rsi, rax
    call PLT.fermi_ioctl_pramin
    jmp .ret
.ioc_pm:
    mov rsi, rax
    call PLT.fermi_ioctl_pm
    jmp .ret
.ioc_submit:
    mov rsi, rax
    call PLT.fermi_ioctl_submit
    jmp .ret
.ioc_uptr:
    mov rsi, rax
    call PLT.fermi_ioctl_userptr
    jmp .ret
.ioc_fence:
    mov rsi, rax
    call PLT.fermi_ioctl_fence_wait
    jmp .ret
.ioc_valloc:
    mov rsi, rax
    call PLT.fermi_ioctl_vram_alloc
    jmp .ret
.ioc_vfree:
    mov rsi, rax
    call PLT.fermi_ioctl_vram_free
    jmp .ret
.ioc_stat:
    mov rdi, [rbx + FCTX_FDEV]
    mov rsi, rax
    call PLT.fermi_ioctl_gpu_stat
    jmp .ret
.ioc_telem:
    mov rdi, [rbx + FCTX_FDEV]
    mov rsi, rax
    call PLT.fermi_ioctl_telem_v1
    jmp .ret
.eperm:
    mov rax, -EPERM
    jmp .ret
.ebusy:
    mov rax, -EBUSY
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 16
    pop rbx
    kret
kendfunc fermi_ioctl

klfunc fermi_mmap_op
    mov rdi, [rdi + OFF_FILE_PRIV]
    call PLT.fermi_dma_mmap
    kret
kendfunc fermi_mmap_op

kmod_noexec_stack

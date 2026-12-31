; =============================================================================
; fermi_bridge_ioctl.asm - Pure FASM2 Ring-0 /dev/fermi0 file_operations & IOCTL
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __this_module
extrn g_fdev
extrn __kmalloc_noprof
extrn kfree
extrn mutex_init_generic
extrn mutex_lock
extrn mutex_unlock
extrn _copy_from_user
extrn _copy_to_user
extrn pcie_capability_read_word
extrn fermi_bridge_irq_set
extrn fermi_dma_release_all
extrn fermi_dma_ioctl_alloc
extrn fermi_dma_ioctl_pages
extrn fermi_dma_ioctl_free
extrn fermi_dmabuf_ioctl_export
extrn fermi_ioctl_wait_irq
extrn fermi_ioctl_pramin
extrn fermi_ioctl_pm
extrn fermi_ioctl_submit
extrn fermi_ioctl_userptr
extrn fermi_ioctl_fence_wait
extrn fermi_ioctl_vram_alloc
extrn fermi_ioctl_vram_free
extrn fermi_ioctl_gpu_stat
extrn fermi_ioctl_telem_v1
extrn fermi_pm_release_ctx
extrn fermi_vram_release_ctx
extrn fermi_irq_read
extrn fermi_irq_poll
extrn fermi_dma_mmap
extrn capable

section '.rodata' align 8
kobj fermi_fops
    sfield fermi_fops, OFF_FOPS_OWNER, dq __this_module
    sfield fermi_fops, OFF_FOPS_READ,  dq fermi_irq_read
    sfield fermi_fops, OFF_FOPS_POLL,  dq fermi_irq_poll
    sfield fermi_fops, OFF_FOPS_IOCTL, dq fermi_ioctl
    sfield fermi_fops, OFF_FOPS_MMAP,  dq fermi_mmap_op
    sfield fermi_fops, OFF_FOPS_OPEN,  dq fermi_open
    sfield fermi_fops, OFF_FOPS_REL,   dq fermi_release
    send   fermi_fops, SZ_FILE_OPERATIONS
kendobj fermi_fops

section '.text' executable align 16

klfunc fermi_open
    push rbx
    push r12
    mov r12, [g_fdev]
    test r12, r12
    jz .enodev
    mov rbx, rsi                ; filp
    mov edi, SZ_FILE_CTX
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rax + FCTX_FDEV], r12
    mov rcx, [r12 + FDEV_IRQ_CNT]
    mov [rax + FCTX_SEEN_IRQ], rcx
    mov [rbx + OFF_FILE_PRIV], rax
    lea rdi, [rax + FCTX_LOCK]
    call PLT.mutex_init_generic
    lock inc dword [r12 + FDEV_CLIENTS]
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
    jmp .ret
.enomem:
    mov eax, -ENOMEM
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_open

klfunc fermi_release
    push rbx
    mov rbx, [rsi + OFF_FILE_PRIV]
    test rbx, rbx
    jz .ok
    mov rax, [rbx + FCTX_FDEV]
    test rax, rax
    jz .rel_v
    cmp dword [rbx + FCTX_ARMED], 0
    je .dec_cli
    cmp dword [rax + FDEV_CLIENTS], 1
    ja .dec_cli                 ; never disarm MSI while other clients or HW VBlank active!
    cmp dword [rax + FDEV_VBL_MASK], 0
    jne .dec_cli
    mov rdi, rax
    xor esi, esi
    xor edx, edx
    call PLT.fermi_bridge_irq_set
    mov rax, [rbx + FCTX_FDEV]
.dec_cli:
    lock dec dword [rax + FDEV_CLIENTS]
.rel_v:
    mov rdi, rbx
    call PLT.fermi_vram_release_ctx ; drain in-flight fence + release exclusive compute owner first!
    mov rdi, rbx
    call PLT.fermi_pm_release_ctx
    mov rdi, rbx
    call PLT.fermi_dma_release_all
    mov rdi, rbx
    call PLT.kfree
.ok:
    xor eax, eax
    pop rbx
    kret
kendfunc fermi_release

klfunc fermi_ioctl_info
    push rbx
    push r12
    sub rsp, 104                ; [rsp]=info(88B), [rsp+96]=lnksta(2B)
    mov rbx, rdi                ; fdev
    mov r12, rsi                ; arg
    mov rdi, rsp
    xor eax, eax
    mov ecx, SZ_UAPI_INFO / 8
    rep stosq
    mov dword [rsp + UINFO_ABI_VER], FERMI_BRIDGE_ABI_VER
    mov rdx, [rbx + FDEV_PDEV]
    mov ax, [rdx + OFF_PCI_VENDOR]
    mov [rsp + UINFO_VENDOR], ax
    mov ax, [rdx + OFF_PCI_DEVICE]
    mov [rsp + UINFO_DEVICE], ax
    mov rax, [rdx + OFF_PCI_BUS]
    xor ecx, ecx
    test rax, rax
    jz .bus_ok
    movzx ecx, byte [rax + OFF_BUS_NUMBER]
.bus_ok:
    mov [rsp + UINFO_PCI_BUS], ecx
    mov eax, [rdx + OFF_PCI_DEVFN]
    mov [rsp + UINFO_PCI_DEVFN], eax
    ; BAR0
    mov rax, [rdx + OFF_PCI_RES0 + OFF_RES_START]
    mov [rsp + UINFO_BAR0_PHYS], rax
    mov rcx, [rdx + OFF_PCI_RES0 + OFF_RES_END]
    xor r8d, r8d
    test rcx, rcx
    jz .b0sz
    sub rcx, rax
    lea r8, [rcx + 1]
.b0sz:
    mov [rsp + UINFO_BAR0_SIZE], r8
    ; BAR1
    mov rax, [rdx + OFF_PCI_RES0 + SZ_RESOURCE + OFF_RES_START]
    mov [rsp + UINFO_BAR1_PHYS], rax
    mov rcx, [rdx + OFF_PCI_RES0 + SZ_RESOURCE + OFF_RES_END]
    xor r8d, r8d
    test rcx, rcx
    jz .b1sz
    sub rcx, rax
    lea r8, [rcx + 1]
.b1sz:
    mov [rsp + UINFO_BAR1_SIZE], r8
    xor eax, eax
    cmp dword [rbx + FDEV_MSI_EN], 0
    setne al
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    jz .no_arm
    or eax, 2
.no_arm:
    cmp dword [rbx + FDEV_KMS_ACTIVE], 0
    jz .no_kms
    or eax, 4
.no_kms:
    or eax, FERMI_CAP_V60_ALL

include 'fermi_bridge_ioctl_p2.inc'

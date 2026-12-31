; =============================================================================
; fermi_bridge_vram_alloc_p3.inc - Ring-0 Resource Init/Fini (BAR1 WC + Buffers)
; =============================================================================

; int fermi_r0_res_init(struct fermi_dev *fdev, struct pci_dev *pdev)
kfunc fermi_r0_res_init
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_init_generic
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_init_generic
    mov dword [rbx + FDEV_PM_MHZ], 540
    mov dword [rbx + FDEV_THERM_CAP], 75
    mov dword [rbx + FDEV_IB_PUT], 0xFFFFFFFF ; sync HW IB_PUT once on first submit
    mov qword [rbx + FDEV_FENCE_SEQ], 16 ; start above cold-boot init seq=1
    mov qword [rbx + FDEV_COMP_SEQ], 16 ; cold-boot fence parity (diff=0 < 12 backpressure!)
    mov r8, [rbx + FDEV_BAR0]
    test r8, r8
    jz .no_ch0_snap
    mov eax, [r8 + 0x003000]    ; snapshot cold-boot NV_PFIFO_CH_BASE (0x003000) for self-heal
    test eax, 0x80000000
    jz .no_ch0_snap
    mov [rbx + FDEV_CH0_BIND], eax
.no_ch0_snap:
    mov rdi, r12
    mov esi, 1
    xor edx, edx
    mov ecx, FERMI_BAR1_KMAP_SZ
    call PLT.pci_iomap_wc_range
    mov [rbx + FDEV_BAR1], rax
    test rax, rax
    jz .alloc_bufs
    ; Fail-closed verify Ch0 PDE[11] is 4 KiB SPT (lo bit0 LPT==0 AND hi bit0 SPT==1)!
    ; Refuses 128 KiB LPT (GF108 hardware swizzles LPT bits [15:14]<->[13:10] vs linear EVO!).
    mov rdi, rbx
    mov esi, 0x00110000 + (11 * 8)
    call PLT.fermi_vram_rd32
    test eax, 1
    jnz .no_disp_dma
    mov rdi, rbx
    mov esi, 0x00110000 + (11 * 8) + 4
    call PLT.fermi_vram_rd32
    test eax, 1
    jz .no_disp_dma
    mov dword [rbx + FDEV_DISP_DMA_OK], 1
.no_disp_dma:
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    mov esi, 4096
    lea rdx, [rbx + FDEV_FENCE_DMA]
    mov ecx, K_GFP_KERNEL or K_GFP_ZERO
    xor r8d, r8d
    call PLT.dma_alloc_attrs
    test rax, rax
    jz .alloc_bufs
    mov rcx, [rbx + FDEV_FENCE_DMA]
    mov rdx, rcx
    shr rdx, 40
    test rdx, rdx
    jz .map_fence
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    mov esi, 4096
    mov rdx, rax
    xor r8d, r8d
    call PLT.dma_free_attrs
    mov qword [rbx + FDEV_FENCE_DMA], 0
    jmp .alloc_bufs
.map_fence:
    mov [rbx + FDEV_FENCE_CPU], rax
    shr rcx, 12
    and rcx, 0x0FFFFFFF
    shl rcx, 4
    mov rdx, 0x0000000500000001 ; GF100_TARGET_SYS_SNOOP(2) | VOL | PRESENT
    or rcx, rdx
    mov r8, [rbx + FDEV_BAR1]
    mov [r8 + FERMI_FENCE_SPT_OFF], rcx
    sfence
    mov rax, [r8 + FERMI_FENCE_SPT_OFF]
    lfence
    mov rdi, [rbx + FDEV_BAR0]
    call PLT.fermi_mmu_tlb_flush_ch0
.alloc_bufs:
    mov edi, 16384
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rbx + FDEV_PB_BUF], rax
    mov edi, FERMI_UPTR_CHUNK_PGS * 8
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rbx + FDEV_UPTR_PAGES], rax
    mov edi, FERMI_UPTR_CHUNK_PGS * 8
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rbx + FDEV_UPTR_DMAS], rax
    mov edi, FERMI_VRAM_SLOTS_MAX * SZ_VRAM_SLOT
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rbx + FDEV_VRAM_SLOTS], rax
    mov rdi, rbx
    call PLT.fermi_pm_idle_start
    xor eax, eax
    jmp .ret
.enomem:
    mov rdi, rbx
    mov rsi, r12
    call fermi_r0_res_fini
    mov eax, -ENOMEM
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_r0_res_init

; void fermi_r0_res_fini(struct fermi_dev *fdev, struct pci_dev *pdev)
kfunc fermi_r0_res_fini
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rbx
    call PLT.fermi_pm_idle_stop
    mov rdi, [rbx + FDEV_VRAM_SLOTS]
    call PLT.kfree
    mov qword [rbx + FDEV_VRAM_SLOTS], 0
    mov rdi, [rbx + FDEV_UPTR_DMAS]
    call PLT.kfree
    mov qword [rbx + FDEV_UPTR_DMAS], 0
    mov rdi, [rbx + FDEV_UPTR_PAGES]
    call PLT.kfree
    mov qword [rbx + FDEV_UPTR_PAGES], 0
    mov rdi, [rbx + FDEV_PB_BUF]
    call PLT.kfree
    mov qword [rbx + FDEV_PB_BUF], 0
    mov rdx, [rbx + FDEV_FENCE_CPU]
    test rdx, rdx
    jz .unmap_b1
    mov r8, [rbx + FDEV_BAR1]
    test r8, r8
    jz .free_fpg
    mov qword [r8 + FERMI_FENCE_SPT_OFF], 0
    sfence
    mov rax, [r8 + FERMI_FENCE_SPT_OFF]
    lfence
    mov rdi, [rbx + FDEV_BAR0]
    call PLT.fermi_mmu_tlb_flush_ch0
.free_fpg:
    lea rdi, [r12 + OFF_PCI_DEV_DEV]
    mov esi, 4096
    mov rdx, [rbx + FDEV_FENCE_CPU]
    mov rcx, [rbx + FDEV_FENCE_DMA]
    xor r8d, r8d
    call PLT.dma_free_attrs
    mov qword [rbx + FDEV_FENCE_CPU], 0
    mov qword [rbx + FDEV_FENCE_DMA], 0
.unmap_b1:
    mov rsi, [rbx + FDEV_BAR1]
    test rsi, rsi
    jz .done
    mov rdi, r12
    call PLT.pci_iounmap
    mov qword [rbx + FDEV_BAR1], 0
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_r0_res_fini
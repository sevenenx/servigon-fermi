; =============================================================================
; fermi_daemon_gtt.inc - Ring-0 /dev/fermi0 512 MiB PCIe GTT & DMA-BUF Manager
; Maps Ch0 PDE[12..15] (0x60000000..0x7FFFFFFF) via 1 MiB SPT @ FD_VRAM_GTT_SPT
; with GF100_TARGET_SYS_SNOOP = 2 + SCM_RIGHTS dma-buf fd passing over AF_UNIX!
; Gracefully stays inactive (fd_bridge_fd = -1) on pure uio_pci_generic mode.
; =============================================================================

SYS_IOCTL               = 16
SYS_SENDMSG             = 46
FD_VA_GTT               = 0x60000000
FD_GTT_BYTES            = 0x20000000         ; 512 MiB PCIe Host GTT
FD_VRAM_GTT_SPT         = 0x00400000         ; 1 MiB (4 x 256 KiB FULL SPTs)
FD_GTT_MAX              = 64
FD_GTT_ENT              = 24                 ; [0]=va, [8]=sz, [16]=hdl, [20]=cid

FERMI_IOC_INFO          = 0x80584601
FERMI_IOC_ALLOC_DMA     = 0xC0284602
FERMI_IOC_GET_PAGES     = 0xC0184603
FERMI_IOC_FREE_DMA      = 0x40084604
FERMI_IOC_EXPORT_DMABUF = 0xC0104605
FERMI_IOC_IRQ_CTL       = 0x40084606
FERMI_IOC_WAIT_IRQ      = 0xC0184607

; fd_gtt_init() - probe /dev/fermi0, setup Ch0 PDE[12..15], arm MSI if live
fd_gtt_init:
    push rbx
    push r12
    mov dword [fd_bridge_fd], -1
    mov dword [fd_msi_armed], 0
    test r15d, r15d
    jz .out
    mov eax, SYS_OPEN
    lea rdi, [s_dev_fermi0]
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .out
    mov dword [fd_bridge_fd], eax
    mov edi, eax
    mov esi, FERMI_IOC_INFO
    lea rdx, [gtt_io_buf]
    mov eax, SYS_IOCTL
    syscall
    test rax, rax
    js .close_fail
    mov rax, qword [gtt_io_buf + 56]         ; info.irq_count
    mov qword [fd_msi_seen], rax
    mov r12d, dword [gtt_io_buf + 48]        ; info.msi_enabled
    ; Zero full 1 MiB GTT SPT directly via BAR1 (0 PRAMIN race with Ring-0 KMS!)
    mov rdi, qword [bar1_ctx + BAR1_BASE]
    add rdi, FD_BAR1_GTT_SPT
    xor eax, eax
    mov ecx, 131072                          ; 1 MiB as 64-bit WC writes
    rep stosq
    sfence
    mov rax, qword [bar1_ctx + BAR1_BASE]
    mov rax, qword [rax + FD_BAR1_GTT_SPT]   ; BAR1 readback drains PCIe posted writes
    lfence
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov dword [rax + 0x070000], 1            ; NV_PBFB_FLUSH -> DDR3 before PDE/TLB
    mov eax, dword [rax + 0x070000]
    ; Program Ch0 PDE[12..15] -> 4 x 256 KiB FULL SPTs (512 MiB total!)
    xor rbx, rbx
.pde_lp:
    cmp rbx, 4
    jae .pde_done
    mov rax, rbx
    shl rax, 18                              ; +256 KiB per PDE
    lea rdi, [FD_VRAM_GTT_SPT + rax]
    mov esi, GF100_PDE_PTSZ_FULL
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_PD + 12*8 + rbx*8]
    call pramin_wr64
    inc rbx
    jmp .pde_lp
.pde_done:
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    ; GF108 (0xc1) silicon erratum: clear PCIe DevCtl Enable No-Snoop (bit11 @ 0x088080)
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    and dword [rax + 0x088080], 0xFFFFF7FF
    test r12d, 1
    jz .out
    mov dword [gtt_io_buf + 0], 1            ; enable = 1
    mov dword [gtt_io_buf + 4], 0            ; mask = 0 (stall+nonstall PGRAPH)
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_IRQ_CTL
    lea rdx, [gtt_io_buf]
    syscall
    test rax, rax
    js .out
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov byte [rax + 0x088068], 0xFF          ; GF108M (g84/gf100) MSI edge re-arm
    mov dword [fd_msi_armed], 1
    jmp .out
.close_fail:
    mov eax, SYS_CLOSE
    mov edi, dword [fd_bridge_fd]
    syscall
    mov dword [fd_bridge_fd], -1
.out:
    pop r12
    pop rbx
    ret

; fd_gtt_set_ptes(rdi=gpu_va, rsi=dma_arr_or_0, edx=n_pages) - lockless BAR1 WC!
fd_gtt_set_ptes:
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi
    sub r12, FD_VA_GTT
    shr r12, 12                              ; starting PTE index (0..131071)
    mov r13, rsi                             ; dma_addrs[] or 0 (unmap)
    mov r14d, edx
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    add rbx, FD_BAR1_GTT_SPT
    lea rbx, [rbx + r12*8]                   ; BAR1 WC direct ptr (ZERO PRAMIN/0x1700 touch!)
    xor r12d, r12d
.lp:
    cmp r12d, r14d
    jae .done
    xor eax, eax
    test r13, r13
    jz .wr
    mov rdi, qword [r13 + r12*8]
    mov esi, GF100_TARGET_SYS_SNOOP
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    bts rax, 32                              ; GF100 PTE bit32 = VOL (coherent w/ CPU!)
.wr:
    mov qword [rbx + r12*8], rax
    inc r12d
    jmp .lp
.done:
    sfence
    mov rax, qword [rbx]                     ; BAR1 readback drains PCIe posted writes
    lfence
    mov rax, qword [hal_ctx + HAL_BAR0_BASE]
    mov dword [rax + 0x070000], 1            ; NV_PBFB_FLUSH -> DDR3 before TLB flush!
    mov eax, dword [rax + 0x070000]
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; fd_gtt_find_va(rdi=size) -> rax=va (64 KiB aligned) or -1
fd_gtt_find_va:
    mov r8, FD_VA_GTT
    mov r9, FD_VA_GTT + FD_GTT_BYTES
.restart:
    lea r10, [r8 + rdi]
    cmp r10, r8
    jb .fail
    cmp r10, r9
    ja .fail
    lea rsi, [fd_gtt_tab]
    xor ecx, ecx
.lp:
    cmp ecx, FD_GTT_MAX
    jae .ok
    cmp dword [rsi + 20], 0
    je .nxt
    mov rax, qword [rsi + 0]
    mov rdx, qword [rsi + 8]
    add rdx, rax
    cmp rax, r10
    jae .nxt
    cmp r8, rdx
    jae .nxt
    lea r8, [rdx + 0xFFFF]
    and r8, -65536
    jmp .restart
.nxt:
    add rsi, FD_GTT_ENT
    inc ecx
    jmp .lp
.ok:
    mov rax, r8
    ret
.fail:
    mov rax, -1
    ret

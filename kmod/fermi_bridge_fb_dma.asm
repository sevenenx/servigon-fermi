; =============================================================================
; fermi_bridge_fb_dma.asm - Fast Ring-0 0x9039 M2MF Display FB Band DMA (v6.1)
; Strict lock order: acquires PFIFO_LOCK(1) -> PM_LOCK(2) ONLY (caller MUST NOT
; hold DISP_LOCK(3)!). Transfers shadow vmalloc rows -> Ch0 PDE[11] 0x58000000.
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn mutex_lock
extrn mutex_unlock
extrn vmalloc_to_page
extrn dma_map_page_attrs
extrn dma_unmap_page_attrs
extrn fermi_uptr_write_gtt_ptes
extrn fermi_pfifo_run_m2mf
extrn fermi_pm_ensure_balanced_locked

section '.text' executable align 16

; int fermi_disp_dma_band(rdi=fdev, rsi=vaddr, rdx=dst_gpu_va, ecx=bytes) -> eax (0=ok)
kfunc fermi_disp_dma_band
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 48                 ; [0]=rem, [8]=vaddr, [16]=dst_va, [24]=chunk, [32]=mapped, [40]=pgoff
    mov rbx, rdi
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR0], 0
    je .enodev
    cmp qword [rbx + FDEV_BAR1], 0
    je .enodev
    cmp qword [rbx + FDEV_UPTR_DMAS], 0
    je .enodev
    mov eax, ecx
    test eax, eax
    jz .ok
    mov [rsp + 0], rax          ; rem
    mov [rsp + 8], rsi          ; vaddr
    mov [rsp + 16], rdx         ; dst_va
.chunk_lp:
    mov rax, [rsp + 0]
    test rax, rax
    jz .ok
    mov r13, [rsp + 8]
    mov r14, r13
    and r14, 4095               ; pg_off
    mov [rsp + 40], r14
    mov rcx, (FERMI_UPTR_CHUNK_PGS shl 12)
    sub rcx, r14
    cmp rax, rcx
    cmova rax, rcx
    cmp rax, 65536
    jbe .sz_ok
    and rax, -4096              ; 4 KiB multiple for >64 KiB 2D 0x9039 M2MF lines
.sz_ok:
    mov [rsp + 24], rax         ; chunk
    lea r15, [r14 + rax + 4095]
    shr r15, 12                 ; n_pages (1..1024)
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov rdi, rbx
    call PLT.fermi_pm_ensure_balanced_locked
    mov dword [rsp + 32], 0     ; mapped = 0
    mov r12, r13
    and r12, -4096              ; page-aligned vaddr cursor
.map_lp:
    mov eax, [rsp + 32]
    cmp eax, r15d
    jae .fire_dma
    mov rdi, r12
    call PLT.vmalloc_to_page
    test rax, rax
    jz .map_err
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rsi, rax
    xor edx, edx
    mov ecx, 4096
    mov r8d, K_DMA_TO_DEV
    xor r9d, r9d
    call PLT.dma_map_page_attrs
    cmp rax, K_DMA_ERR_VAL
    je .map_err
    mov rcx, rax
    shr rcx, 40
    test rcx, rcx
    jnz .map_err_cur
    mov edx, [rsp + 32]
    mov rcx, [rbx + FDEV_UPTR_DMAS]
    mov [rcx + rdx*8], rax
    inc dword [rsp + 32]
    add r12, 4096
    jmp .map_lp
.fire_dma:
    mov r8, [rbx + FDEV_BAR1]
    mov r9, [rbx + FDEV_BAR0]
    mov rdx, [rbx + FDEV_UPTR_DMAS]
    mov ecx, r15d
    call PLT.fermi_uptr_write_gtt_ptes
    mov rdi, rbx
    mov rsi, [rsp + 40]
    add rsi, FERMI_UPTR_GTT_BASE
    mov rdx, [rsp + 16]
    mov ecx, [rsp + 24]
    call PLT.fermi_pfifo_run_m2mf
    mov r14, rax
    mov r8, [rbx + FDEV_BAR1]
    mov r9, [rbx + FDEV_BAR0]
    xor edx, edx
    mov ecx, r15d
    call PLT.fermi_uptr_write_gtt_ptes
    jmp .unmap
.map_err_cur:
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rsi, rax
    mov edx, 4096
    mov ecx, K_DMA_TO_DEV
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
.map_err:
    mov r14, -ENOMEM
.unmap:
    xor r12d, r12d
.unmap_lp:
    cmp r12d, [rsp + 32]
    jae .unlk
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rax, [rbx + FDEV_UPTR_DMAS]
    mov rsi, [rax + r12*8]
    mov edx, 4096
    mov ecx, K_DMA_TO_DEV
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
    inc r12d
    jmp .unmap_lp
.unlk:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    test r14, r14
    js .ret_err
    mov rax, [rsp + 24]
    add [rsp + 8], rax
    add [rsp + 16], rax
    sub [rsp + 0], rax
    jmp .chunk_lp
.ok:
    xor eax, eax
    jmp .ret
.ret_err:
    mov eax, r14d
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    add rsp, 48
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_disp_dma_band

kmod_noexec_stack

; =============================================================================
; fermi_hal.inc - 3-Call Portable GPU HAL (Linux Ring-3 & future Servigon OS)
;   1. hal_mmio_rd32 / hal_mmio_wr32 (BAR0 MMIO window)
;   2. hal_dma_alloc                 (Coherent DMA arena: cpu_ptr + gpu_iova)
;   3. hal_irq_wait                  (Interrupt / fence wait hook)
; =============================================================================

; HalCtx layout (80 bytes)
HAL_BAR0_BASE   = 0      ; qword CPU virtual pointer to BAR0
HAL_BAR0_SIZE   = 8      ; qword mapped BAR0 size in bytes
HAL_BAR0_FD     = 16     ; qword fd (or -1)
HAL_BAR0_RW     = 24     ; qword 0=strict RO, 1=RW allowed
HAL_DMA_BASE    = 32     ; qword CPU virtual base of DMA arena
HAL_DMA_IOVA    = 40     ; qword GPU bus/IOVA base of DMA arena
HAL_DMA_USED    = 48     ; qword current bump offset
HAL_DMA_CAP     = 56     ; qword total DMA arena bytes
HAL_IRQ_FD      = 64     ; qword eventfd / irq handle (-1 if polling)
HAL_WR_COUNT    = 72     ; qword total MMIO writes issued (audit counter)
HAL_PRAMIN_FD   = 80     ; qword /dev/fermi0 fd if Ring-0 locked PRAMIN available (-1 else)
HAL_CTX_SIZE    = 88

HAL_SYS_IOCTL        = 16
HAL_IOC_PRAMIN_OP    = 0xC0184608            ; _IOWR('F', 8, struct fermi_pramin_op)

; hal_bar0_open_ro(rdi=path, rsi=map_len, rdx=hal_ctx) -> rax (0=ok, <0=errno)
; Guarantees strict read-only open(O_RDONLY) + mmap(PROT_READ, MAP_SHARED).
hal_bar0_open_ro:
    push rbx
    push r12
    push r13
    mov r12, rdx
    mov r13, rsi
    mov qword [r12 + HAL_BAR0_BASE], 0
    mov qword [r12 + HAL_BAR0_SIZE], 0
    mov qword [r12 + HAL_BAR0_FD], -1
    mov qword [r12 + HAL_BAR0_RW], 0
    mov qword [r12 + HAL_WR_COUNT], 0
    mov qword [r12 + HAL_PRAMIN_FD], -1
    mov eax, SYS_OPEN
    mov esi, O_RDONLY
    xor edx, edx
    syscall
    test rax, rax
    js .fail
    mov rbx, rax
    mov [r12 + HAL_BAR0_FD], rbx
    mov eax, SYS_MMAP
    xor edi, edi
    mov rsi, r13
    mov edx, PROT_READ
    mov r10d, MAP_SHARED
    mov r8, rbx
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .fail_close
    mov [r12 + HAL_BAR0_BASE], rax
    mov [r12 + HAL_BAR0_SIZE], r13
    xor eax, eax
    jmp .out
.fail_close:
    push rax
    mov eax, SYS_CLOSE
    mov rdi, rbx
    syscall
    mov qword [r12 + HAL_BAR0_FD], -1
    pop rax
.fail:
.out:
    pop r13
    pop r12
    pop rbx
    ret

; hal_bar0_close(rdi=hal_ctx)
hal_bar0_close:
    push rbx
    mov rbx, rdi
    mov rdi, [rbx + HAL_BAR0_BASE]
    test rdi, rdi
    jz .chk_fd
    mov rsi, [rbx + HAL_BAR0_SIZE]
    mov eax, SYS_MUNMAP
    syscall
    mov qword [rbx + HAL_BAR0_BASE], 0
.chk_fd:
    mov rdi, [rbx + HAL_BAR0_FD]
    cmp rdi, 0
    jl .done
    mov eax, SYS_CLOSE
    syscall
    mov qword [rbx + HAL_BAR0_FD], -1
.done:
    pop rbx
    ret

; hal_mmio_rd32(rdi=hal_ctx, esi=offset) -> eax (0xFFFFFFFF on OOB)
hal_mmio_rd32:
    mov r8d, esi
    lea r9, [r8 + 4]
    cmp r9, [rdi + HAL_BAR0_SIZE]
    ja .oob
    mov rcx, [rdi + HAL_BAR0_BASE]
    test rcx, rcx
    jz .oob
    lfence
    mov eax, dword [rcx + r8]
    ret
.oob:
    mov eax, 0xFFFFFFFF
    ret

; hal_mmio_wr32(rdi=hal_ctx, esi=offset, edx=val) -> eax (0=ok, -1=blocked/OOB)
hal_mmio_wr32:
    cmp qword [rdi + HAL_BAR0_RW], 0
    je .deny
    mov r8d, esi
    lea r9, [r8 + 4]
    cmp r9, [rdi + HAL_BAR0_SIZE]
    ja .deny
    mov rcx, [rdi + HAL_BAR0_BASE]
    test rcx, rcx
    jz .deny
    mov dword [rcx + r8], edx
    sfence
    inc qword [rdi + HAL_WR_COUNT]
    xor eax, eax
    ret
.deny:
    mov eax, -1
    ret

; hal_dma_init_arena(rdi=hal_ctx, rsi=cap_bytes, rdx=iova_base) -> rax (0=ok)
hal_dma_init_arena:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov eax, SYS_MMAP
    xor edi, edi
    mov rsi, r12
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_PRIVATE or MAP_ANONYMOUS
    mov r8, -1
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .err
    mov [rbx + HAL_DMA_BASE], rax
    mov [rbx + HAL_DMA_IOVA], r13
    mov qword [rbx + HAL_DMA_USED], 0
    mov [rbx + HAL_DMA_CAP], r12
    mov qword [rbx + HAL_IRQ_FD], -1
    xor eax, eax
    jmp .ret
.err:
.ret:
    pop r13
    pop r12
    pop rbx
    ret

; hal_dma_alloc(rdi=hal_ctx, rsi=size, rdx=align_pow2) -> rax=cpu_ptr, rdx=iova
hal_dma_alloc:
    mov r8, [rdi + HAL_DMA_USED]
    lea r9, [rdx - 1]
    add r8, r9
    not r9
    and r8, r9
    lea r10, [r8 + rsi]
    cmp r10, [rdi + HAL_DMA_CAP]
    ja .oom
    mov [rdi + HAL_DMA_USED], r10
    mov rax, [rdi + HAL_DMA_BASE]
    add rax, r8
    mov rdx, [rdi + HAL_DMA_IOVA]
    add rdx, r8
    ret
.oom:
    xor eax, eax
    xor edx, edx
    ret

; hal_irq_wait(rdi=hal_ctx, esi=timeout_us) -> eax (0=ready/poll)
hal_irq_wait:
    xor eax, eax
    ret

; =============================================================================
; fermi_uio.inc - Bare-Metal Ring-3 BAR0 & BAR1 RW Openers (uio_pci_generic/mock)
; Works without Intel VT-d/IOMMU on ThinkPad T530 (i7-3610QM) + Servigon OS!
; =============================================================================

; Bar1Ctx struct (24 bytes): base_ptr(+0), map_len(+8), fd(+16)
BAR1_BASE     = 0
BAR1_SIZE     = 8
BAR1_FD       = 16
BAR1_CTX_SIZE = 24

; hal_bar0_open_rw(rdi=path, rsi=map_len, rdx=hal_ctx) -> rax (0=ok, <0=errno)
hal_bar0_open_rw:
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
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .fail
    mov rbx, rax
    mov [r12 + HAL_BAR0_FD], rbx
    mov eax, SYS_MMAP
    xor edi, edi
    mov rsi, r13
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_SHARED
    mov r8, rbx
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .fail_close
    mov [r12 + HAL_BAR0_BASE], rax
    mov [r12 + HAL_BAR0_SIZE], r13
    mov qword [r12 + HAL_BAR0_RW], 1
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

; hal_bar1_open_rw(rdi=path, rsi=map_len, rdx=bar1_ctx) -> rax (0=ok, <0=errno)
hal_bar1_open_rw:
    push rbx
    push r12
    push r13
    mov r12, rdx
    mov r13, rsi
    mov qword [r12 + BAR1_BASE], 0
    mov qword [r12 + BAR1_SIZE], 0
    mov qword [r12 + BAR1_FD], -1
    mov eax, SYS_OPEN
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .fail
    mov rbx, rax
    mov [r12 + BAR1_FD], rbx
    mov eax, SYS_MMAP
    xor edi, edi
    mov rsi, r13
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_SHARED
    mov r8, rbx
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .fail_close
    mov [r12 + BAR1_BASE], rax
    mov [r12 + BAR1_SIZE], r13
    xor eax, eax
    jmp .out
.fail_close:
    push rax
    mov eax, SYS_CLOSE
    mov rdi, rbx
    syscall
    mov qword [r12 + BAR1_FD], -1
    pop rax
.fail:
.out:
    pop r13
    pop r12
    pop rbx
    ret

; hal_bar1_ring_ib_put(rdi=bar1_ctx, esi=ib_put) -> rings GF100 PFIFO doorbell!
hal_bar1_ring_ib_put:
    mov rax, qword [rdi + BAR1_BASE]
    test rax, rax
    jz .done
    mov dword [rax + NV_USERD_IB_PUT], esi   ; BAR1 + 0x8C = USERD.IB_PUT
    sfence
.done:
    ret

; hal_bar1_close(rdi=bar1_ctx)
hal_bar1_close:
    push rbx
    mov rbx, rdi
    mov rdi, qword [rbx + BAR1_BASE]
    test rdi, rdi
    jz .chk_fd
    mov rsi, qword [rbx + BAR1_SIZE]
    mov eax, SYS_MUNMAP
    syscall
    mov qword [rbx + BAR1_BASE], 0
.chk_fd:
    mov rdi, qword [rbx + BAR1_FD]
    cmp rdi, 0
    jl .done
    mov eax, SYS_CLOSE
    syscall
    mov qword [rbx + BAR1_FD], -1
.done:
    pop rbx
    ret

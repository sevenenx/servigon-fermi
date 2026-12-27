; =============================================================================
; fermi_pramin_bulk.inc - Fast Race-Safe Bulk PRAMIN Copy, wr64 & 4K Page Zero
; =============================================================================

; pramin_wr64(rdi=hal_ctx, rsi=vram_addr, rdx=val64) -> eax (0=ok)
pramin_wr64:
    mov rax, qword [rdi + HAL_PRAMIN_FD]
    test rax, rax
    js .raw
    sub rsp, 32
    mov qword [rsp + 0], rsi
    mov qword [rsp + 8], rdx
    mov dword [rsp + 16], 2                  ; op = WR64 (single locked kernel ioctl!)
    mov dword [rsp + 20], 0
    mov edi, eax
    mov esi, HAL_IOC_PRAMIN_OP
    mov rdx, rsp
    mov eax, HAL_SYS_IOCTL
    syscall
    add rsp, 32
    test rax, rax
    js .io_err
    xor eax, eax
    ret
.io_err:
    mov eax, -1
    ret
.raw:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    call pramin_wr32
    mov rdi, rbx
    lea rsi, [r12 + 4]
    mov rdx, r13
    shr rdx, 32
    call pramin_wr32
    pop r13
    pop r12
    pop rbx
    ret

; pramin_copy_to_vram(rdi=hal_ctx, rsi=vram_dst, rdx=cpu_src, ecx=dwords)
pramin_copy_to_vram:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, ecx
.lp:
    test r14d, r14d
    jz .ok
    mov edx, dword [r13]
    add r13, 4
    mov rdi, rbx
    mov rsi, r12
    call pramin_wr32
    test eax, eax
    jnz .out
    add r12, 4
    dec r14d
    jmp .lp
.ok:
    xor eax, eax
.out:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pramin_zero_4k(rdi=hal_ctx, rsi=vram_4k_addr) -> eax (0=ok)
; Uses locked Ring-0 FERMI_IOC_PRAMIN_OP (ZERO_4K) when HAL_PRAMIN_FD >= 0!
pramin_zero_4k:
    mov rax, qword [rdi + HAL_PRAMIN_FD]
    test rax, rax
    js .raw
    sub rsp, 32
    mov qword [rsp + 0], rsi
    mov qword [rsp + 8], 0
    mov dword [rsp + 16], 3                  ; op = ZERO_4K
    mov dword [rsp + 20], 0
    mov edi, eax
    mov esi, HAL_IOC_PRAMIN_OP
    mov rdx, rsp
    mov eax, HAL_SYS_IOCTL
    syscall
    add rsp, 32
    test rax, rax
    js .zerr
    xor eax, eax
    ret
.zerr:
    mov eax, -1
    ret
.raw:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12, rsi
    mov r15d, 256
.retry:
    mov rdi, rbx
    mov rsi, r12
    call pramin_select_vram
    cmp eax, -1
    je .zbad
    mov r13d, eax
    mov r14d, 1024
.zlp:
    mov rdi, rbx
    mov esi, r13d
    xor edx, edx
    call hal_mmio_wr32
    add r13d, 4
    dec r14d
    jnz .zlp
    mov rdi, rbx
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_rd32
    mov rcx, r12
    shr rcx, 16
    and ecx, 0x00FFFFFF
    cmp eax, ecx
    je .zok
    mov ecx, 2000
.wait:
    pause
    dec ecx
    jnz .wait
    dec r15d
    jnz .retry
.zbad:
    mov eax, -1
    jmp .zout
.zok:
    xor eax, eax
.zout:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pramin_copy_from_vram(rdi=hal_ctx, rsi=vram_src, rdx=cpu_dst, ecx=dwords) -> eax
pramin_copy_from_vram:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, ecx
.lp:
    test r14d, r14d
    jz .ok
    mov rdi, rbx
    mov rsi, r12
    call pramin_rd32
    mov dword [r13], eax
    add r12, 4
    add r13, 4
    dec r14d
    jmp .lp
.ok:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

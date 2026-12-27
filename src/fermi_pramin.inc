; =============================================================================
; fermi_pramin.inc - Race-Safe 100% VRAM-Only PRAMIN Window Engine (GF100/GF108)
; v5.1: When HAL_PRAMIN_FD >= 0 (fermi_bridge.ko v5.1+), ALL PRAMIN ops execute
; via Ring-0 mutex-locked FERMI_IOC_PRAMIN_OP (ZERO direct Ring-3 0x1700 access!).
; Fallback for legacy/UIO/mock mode uses polite retry-safe BAR0 window access.
; =============================================================================

; pramin_select_vram(rdi=hal_ctx, rsi=vram_addr) -> eax=bar0_offset (or -1)
pramin_select_vram:
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    mov rdx, r12
    shr rdx, 16
    and edx, 0x00FFFFFF
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_wr32
    test eax, eax
    jnz .err
    mov rdi, rbx
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_rd32                       ; PCIe ordering flush
    mov eax, r12d
    and eax, 0xFFFF
    add eax, NV_PRAMIN_BASE
    pop r12
    pop rbx
    ret
.err:
    mov eax, -1
    pop r12
    pop rbx
    ret

; pramin_rd32(rdi=hal_ctx, rsi=vram_addr) -> eax
pramin_rd32:
    mov rax, qword [rdi + HAL_PRAMIN_FD]
    test rax, rax
    js .raw
    sub rsp, 32
    mov qword [rsp + 0], rsi                 ; vram_addr
    mov qword [rsp + 8], 0                   ; val64
    mov dword [rsp + 16], 0                  ; op = RD32
    mov dword [rsp + 20], 0                  ; flags
    mov edi, eax
    mov esi, HAL_IOC_PRAMIN_OP
    mov rdx, rsp
    mov eax, HAL_SYS_IOCTL
    syscall
    mov ecx, dword [rsp + 8]
    add rsp, 32
    test rax, rax
    js .io_err
    mov eax, ecx
    ret
.io_err:
    mov eax, 0xFFFFFFFF
    ret
.raw:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13d, 16384
.retry:
    mov rdi, rbx
    mov rsi, r12
    call pramin_select_vram
    cmp eax, -1
    je .bad
    mov rdi, rbx
    mov esi, eax
    call hal_mmio_rd32
    mov r14d, eax
    mov rdi, rbx
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_rd32
    mov rcx, r12
    shr rcx, 16
    and ecx, 0x00FFFFFF
    cmp eax, ecx
    je .ok
    pause
    dec r13d
    jnz .retry
.bad:
    mov r14d, 0xFFFFFFFF
.ok:
    mov eax, r14d
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pramin_wr32(rdi=hal_ctx, rsi=vram_addr, edx=val) -> eax (0=ok)
pramin_wr32:
    mov rax, qword [rdi + HAL_PRAMIN_FD]
    test rax, rax
    js .raw
    sub rsp, 32
    mov qword [rsp + 0], rsi
    mov edx, edx
    mov qword [rsp + 8], rdx
    mov dword [rsp + 16], 1                  ; op = WR32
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
    push r14
    push r15
    mov rbx, rdi
    mov r12, rsi
    mov r13d, edx
    mov r14d, 16384
.retry:
    mov rdi, rbx
    mov rsi, r12
    call pramin_select_vram
    cmp eax, -1
    je .bad
    mov r15d, eax
    mov rdi, rbx
    mov esi, r15d
    mov edx, r13d
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_rd32
    mov rcx, r12
    shr rcx, 16
    and ecx, 0x00FFFFFF
    cmp eax, ecx
    jne .miss
    mov rdi, rbx
    mov esi, r15d
    call hal_mmio_rd32
    cmp eax, r13d
    je .ok
.miss:
    pause
    dec r14d
    jnz .retry
.bad:
    mov eax, -1
    jmp .out
.ok:
    xor eax, eax
.out:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

include 'fermi_pramin_bulk.inc'

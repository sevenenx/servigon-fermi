; =============================================================================
; fermi_pramin.inc - Race-Safe 100% VRAM-Only PRAMIN Window Engine (GF100/GF108)
; Post-op 0x1700 + readback check prevents corruption when Ring-0 KMS
; (fermi_bridge_vram) concurrently repaints live dual DP at 60 FPS!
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

; pramin_rd32(rdi=hal_ctx, rsi=vram_addr) -> eax (retry-safe vs Ring-0 KMS)
pramin_rd32:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13d, 16384                          ; outlasts any Ring-0 60 Hz KMS burst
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

; pramin_wr32(rdi=hal_ctx, rsi=vram_addr, edx=val) -> eax (0=ok, retry-safe)
pramin_wr32:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12, rsi
    mov r13d, edx
    mov r14d, 16384                          ; outlasts any Ring-0 60 Hz KMS burst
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

; pramin_wr64(rdi=hal_ctx, rsi=vram_addr, rdx=val64) -> eax
pramin_wr64:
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

include 'fermi_pramin_bulk.inc'

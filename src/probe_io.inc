; =============================================================================
; probe_io.inc - Helpers & STRICT_RO Golden Hardware Snapshot Printers
; =============================================================================

read_ptimer64:
    push rbx
    push r12
    push r13
    mov rbx, rdi
.retry:
    mov rdi, rbx
    mov esi, NV_PTIMER_TIME_1
    call hal_mmio_rd32
    mov r12d, eax
    mov rdi, rbx
    mov esi, NV_PTIMER_TIME_0
    call hal_mmio_rd32
    mov r13d, eax
    mov rdi, rbx
    mov esi, NV_PTIMER_TIME_1
    call hal_mmio_rd32
    cmp eax, r12d
    jne .retry
    shl rax, 32
    or rax, r13
    pop r13
    pop r12
    pop rbx
    ret

print_kv_hex:
    push rsi
    call io_puts
    pop rdi
    jmp io_put_hex32

print_kv_u64:
    push rsi
    call io_puts
    pop rdi
    jmp io_put_u64

print_u64_raw:
    push rbx
    push r12
    mov rbx, rsi
    mov r12d, edx
    call io_puts
    mov rdi, rbx
    call io_put_u64
    lea rdi, [s_raw]
    mov esi, r12d
    call print_kv_hex
    lea rdi, [s_rparen]
    call io_puts
    pop r12
    pop rbx
    ret

; rd_print_hex(rdi=label, esi=mmio_off)
rd_print_hex:
    push rdi
    lea rdi, [hal_ctx]
    call hal_mmio_rd32
    mov esi, eax
    pop rdi
    jmp print_kv_hex

; print_golden_snapshot() - STRICT_RO PTOP, GPCPLL, PBUS, PFIFO & FECS snapshot
print_golden_snapshot:
    push r12
    push r13
    ; 1. PTOP topology (GPCs, TPCs/SMs, FBPs) + total VRAM MiB
    lea rdi, [hal_ctx]
    mov esi, NV_PTOP_NUM_GPCS
    call hal_mmio_rd32
    and eax, 0x1F
    lea rdi, [s_ptop]
    mov esi, eax
    call print_kv_u64
    lea rdi, [hal_ctx]
    mov esi, NV_PTOP_NUM_TPCS
    call hal_mmio_rd32
    and eax, 0x1F
    lea rdi, [s_tpcs]
    mov esi, eax
    call print_kv_u64
    lea rdi, [hal_ctx]
    mov esi, NV_PTOP_NUM_FBPS
    call hal_mmio_rd32
    and eax, 0x1F
    mov r12d, eax
    lea rdi, [s_fbps]
    mov esi, r12d
    call print_kv_u64
    lea rdi, [hal_ctx]
    mov esi, NV_PBFB_MEM_AMOUNT
    call hal_mmio_rd32
    imul eax, r12d
    lea rdi, [s_totv]
    mov esi, eax
    call print_kv_u64
    lea rdi, [s_nl]
    call io_puts
    ; 2. GPCPLL (Core/Shader clock coeff: M=[7:0], N=[15:8], P=[21:16])
    lea rdi, [s_pll]
    mov esi, NV_GPCPLL_CFG
    call rd_print_hex
    lea rdi, [hal_ctx]
    mov esi, NV_GPCPLL_COEFF
    call hal_mmio_rd32
    mov r13d, eax
    lea rdi, [s_coef]
    mov esi, r13d
    call print_kv_hex
    lea rdi, [s_pm]
    mov esi, r13d
    and esi, 0xFF
    call print_kv_u64
    lea rdi, [s_pn]
    mov esi, r13d
    shr esi, 8
    and esi, 0xFF
    call print_kv_u64
    lea rdi, [s_pp]
    mov esi, r13d
    shr esi, 16
    and esi, 0x3F
    call print_kv_u64
    lea rdi, [s_nl]
    call io_puts
    ; 3. PBUS (PRAMIN/BAR1/BAR3) & PFIFO & FECS Falcon
    lea rdi, [s_pbus]
    mov esi, NV_PBUS_BAR0_WINDOW
    call rd_print_hex
    lea rdi, [s_b1]
    mov esi, NV_PBUS_BAR1_BLOCK
    call rd_print_hex
    lea rdi, [s_b3]
    mov esi, NV_PBUS_BAR3_BLOCK
    call rd_print_hex
    lea rdi, [s_nl]
    call io_puts
    lea rdi, [s_pfifo]
    mov esi, 0x00002200
    call rd_print_hex
    lea rdi, [s_fb1]
    mov esi, 0x00002254
    call rd_print_hex
    lea rdi, [s_fecs]
    mov esi, NV_FECS_CPUCTL
    call rd_print_hex
    lea rdi, [s_nl]
    call io_puts
    pop r13
    pop r12
    ret

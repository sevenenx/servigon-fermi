; =============================================================================
; fermi_devinit_post.inc - Post-DEVINIT Engine Setup & Summary Reporting
; =============================================================================

; di_post_engine_setup(rdi=di_ctx) - PRI timeouts, 128K bigpage, PBDMA0 mask
di_post_engine_setup:
    push rbx
    mov rbx, rdi
    mov dword [rbx + DI_EXEC], 1
    mov esi, 0x00122310
    mov edx, 0x0003FFFF
    mov ecx, 0x00000800
    call di_mask32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x0012232C
    mov edx, 0x00100064
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00122330
    mov edx, 0x00100064
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00122334
    mov edx, 0x00100064
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00122348
    mov edx, 0x0003FFFF
    mov ecx, 0x00000100
    call di_mask32
    mov rdi, rbx
    mov esi, 0x00100C80
    mov edx, 1
    xor ecx, ecx
    call di_mask32
    mov rdi, rbx
    mov esi, 0x0004013C
    mov edx, 0x10000100
    xor ecx, ecx
    call di_mask32
    pop rbx
    ret

; di_enable_engines_pre_ddr(rdi=di_ctx) - enable PGRAPH/PCOPY + PRI ring pre-script[1]
di_enable_engines_pre_ddr:
    push rbx
    push r12
    mov rbx, rdi
    mov rdi, qword [rbx + DI_HAL]
    mov esi, NV_PMC_ENABLE
    mov edx, 0xF813B1FF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 2000
    call di_sleep_us
    mov rdi, rbx
    call di_privring_start
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C74
    call hal_mmio_rd32
    mov r12d, eax
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x0017E8D8
    mov edx, r12d
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00100800
    mov edx, r12d
    call hal_mmio_wr32
    mov dword [rbx + DI_EXEC], 1
    mov rdi, rbx
    mov esi, 0x00122300
    mov edx, 0x0003FFFF
    mov ecx, 0x00001F40
    call di_mask32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00001D00
    mov edx, 1
    call hal_mmio_wr32
    pop r12
    pop rbx
    ret

; di_print_report(rdi=hal_ctx)
di_print_report:
    push rbx
    mov rbx, rdi
    lea rdi, [s_ok]
    call io_puts
    mov rdi, rbx
    mov esi, 0x0002240C
    call hal_mmio_rd32
    mov edi, eax
    call io_put_hex32
    lea rdi, [s_vram]
    call io_puts
    mov rdi, rbx
    mov esi, NV_PBFB_MEM_AMOUNT
    call hal_mmio_rd32
    mov edi, eax
    call io_put_u64
    lea rdi, [s_therm]
    call io_puts
    mov rdi, rbx
    mov esi, NV_PTHERM_TEMP
    call hal_mmio_rd32
    and eax, 0x1FF
    mov edi, eax
    call io_put_u64
    lea rdi, [s_wr]
    call io_puts
    mov rdi, qword [rbx + HAL_WR_COUNT]
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts
    pop rbx
    ret
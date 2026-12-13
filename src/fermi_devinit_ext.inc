; =============================================================================
; fermi_devinit_ext.inc - GF108M PRI-Ring Startup & NV50+ IO Opcode (0x69)
; =============================================================================

; di_privring_start(rdi=di_ctx) - GF108 PRI ring enumerate + start
di_privring_start:
    push rbx
    mov rbx, rdi
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00122204
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C60
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C4C
    mov edx, 3
    call hal_mmio_wr32
    mov ecx, 100
.wait:
    push rcx
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C4C
    call hal_mmio_rd32
    pop rcx
    test eax, 0x3F
    jz .enum_ok
    push rcx
    mov rdi, rbx
    mov esi, 1000
    call di_sleep_us
    pop rcx
    dec ecx
    jnz .wait
.enum_ok:
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C48
    mov edx, 0x503B4B49
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00121C4C
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00122204
    mov edx, 2
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 2000
    call di_sleep_us
    pop rbx
    ret

; di_op_io_nv50(rdi=di_ctx, esi=port, edx=mask, ecx=data) - opcode 0x69
di_op_io_nv50:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    call di_is_exec
    test eax, eax
    jz .done
    cmp r12d, 0x03C3
    jne .rw_port
    cmp r14d, 1
    jne .rw_port
    mov rdi, rbx
    mov esi, 0x614100
    mov edx, 0xF0800000
    mov ecx, 0x00800000
    call di_mask32
    mov rdi, rbx
    mov esi, 0x00E18C
    mov edx, 0x00020000
    mov ecx, 0x00020000
    call di_mask32
    mov rdi, rbx
    mov esi, 0x614900
    mov edx, 0xF0800000
    mov ecx, 0x00800000
    call di_mask32
    mov rdi, rbx
    mov esi, 0x000200
    mov edx, 0x40000000
    xor ecx, ecx
    call di_mask32
    mov rdi, rbx
    mov esi, 10000
    call di_sleep_us
    mov rdi, rbx
    mov esi, 0x00E18C
    mov edx, 0x00020000
    xor ecx, ecx
    call di_mask32
    mov rdi, rbx
    mov esi, 0x000200
    mov edx, 0x40000000
    mov ecx, 0x40000000
    call di_mask32
    mov rdi, rbx
    mov esi, 0x614100
    mov edx, 0x00800018
    call di_wr32
    mov rdi, rbx
    mov esi, 0x614900
    mov edx, 0x00800018
    call di_wr32
    mov rdi, rbx
    mov esi, 10000
    call di_sleep_us
    mov rdi, rbx
    mov esi, 0x614100
    mov edx, 0x10000018
    call di_wr32
    mov rdi, rbx
    mov esi, 0x614900
    mov edx, 0x10000018
    call di_wr32
.rw_port:
    lea esi, [r12 + 0x00601000]
    mov rdi, rbx
    call di_rd8_bar0
    and eax, r13d
    or eax, r14d
    mov rdi, rbx
    lea esi, [r12 + 0x00601000]
    mov edx, eax
    call di_wr8_bar0
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
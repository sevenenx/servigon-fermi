; =============================================================================
; fermi_devinit_gpio.inc - Exact nv50_gpio_reset (DCB GPIO v0x40, VID0/1/2)
; =============================================================================

; di_gpio_reset(rdi=di_ctx)
di_gpio_reset:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    call di_is_exec
    test eax, eax
    jz .done
    mov r12, qword [rbx + DI_ROM]
    movzx eax, word [r12 + 0x36]             ; DCB table
    movzx r13d, word [r12 + rax + 10]        ; GPIO table
    cmp byte [r12 + r13], 0x40
    jne .done
    movzx eax, byte [r12 + r13 + 1]          ; hdr
    movzx r14d, byte [r12 + r13 + 2]         ; cnt
    movzx r15d, byte [r12 + r13 + 3]         ; len
    add r13d, eax
.lp:
    test r14d, r14d
    jz .done
    mov eax, dword [r12 + r13]
    mov ecx, eax
    shr ecx, 8
    and ecx, 0xFF                            ; func
    cmp ecx, 0xFF
    je .nxt
    push rax
    mov edx, eax
    and edx, 0x1F                            ; line
    bt eax, 24                               ; defs?
    mov ecx, eax
    jc .use_log1
    shr ecx, 27
    jmp .got_lv
.use_log1:
    shr ecx, 29
.got_lv:
    and ecx, 3
    mov r8d, ecx
    shr r8d, 1
    xor r8d, 1
    shl r8d, 1
    and ecx, 1
    or r8d, ecx                              ; ((dir^1)<<1)|out
    mov eax, edx
    shr eax, 3
    lea r9, [gpio_drv_regs]
    mov esi, dword [r9 + rax*4]
    mov ecx, edx
    and ecx, 7
    shl ecx, 2
    mov edx, 3
    shl edx, cl
    shl r8d, cl
    mov rdi, rbx
    mov ecx, r8d
    call di_mask32
    pop rax
    mov r8d, eax
    and r8d, 0x1F                            ; line
    mov ecx, eax
    shr ecx, 25
    and ecx, 1                               ; unk0
    mov edx, eax
    shr edx, 26
    and edx, 1                               ; unk1
    shl edx, 16
    or edx, ecx                              ; (unk1<<16)|unk0
    mov eax, r8d
    shr eax, 4
    lea r9, [gpio_rst_regs]
    mov esi, dword [r9 + rax*4]
    mov ecx, r8d
    and ecx, 15
    mov r8d, 0x00010001
    shl r8d, cl
    shl edx, cl
    mov rdi, rbx
    mov ecx, edx
    mov edx, r8d
    call di_mask32
.nxt:
    add r13d, r15d
    dec r14d
    jmp .lp
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
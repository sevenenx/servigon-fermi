; fermi_disp_dcb_p5.inc - fedid_decode descriptors & refresh rate

    ; Descriptors at offsets 72, 90, 108
    mov ecx, 72
.desc_l:
    cmp ecx, 108
    jg .calc_hz
    lea rsi, [rbx + rcx]
    movzx eax, byte [rsi]
    or al, [rsi + 1]
    or al, [rsi + 2]
    jnz .desc_next
    movzx eax, byte [rsi + 3]
    lea rdi, [r12 + ED_MODEL]
    cmp eax, 0xFC
    je .desc_copy
    lea rdi, [r12 + ED_SERIAL]
    cmp eax, 0xFF
    jne .desc_next
.desc_copy:
    xor edx, edx                     ; n = 0
    mov r8d, 5                       ; k = 5..17
.dc_l:
    cmp r8d, 18
    jge .dc_trim
    movzx eax, byte [rsi + r8]
    cmp al, 0x0A
    je .dc_trim
    test al, al
    jz .dc_trim
    mov [rdi + rdx], al
    inc edx
    inc r8d
    jmp .dc_l
.dc_trim:
    test edx, edx
    jle .dc_end
    cmp byte [rdi + rdx - 1], ' '
    jne .dc_end
    dec edx
    jmp .dc_trim
.dc_end:
    mov byte [rdi + rdx], 0
.desc_next:
    add ecx, 18
    jmp .desc_l
.calc_hz:
    mov eax, [r12 + ED_HTOTAL]
    mov ecx, [r12 + ED_VTOTAL]
    mov edx, [r12 + ED_PCLK_KHZ]
    test eax, eax
    jz .done_ok
    test ecx, ecx
    jz .done_ok
    test edx, edx
    jz .done_ok
    imul ecx, eax                    ; htotal * vtotal
    imul eax, edx, 1000              ; pclk_khz * 1000
    mov edx, ecx
    shr edx, 1
    add eax, edx
    xor edx, edx
    div ecx
    mov [r12 + ED_REFRESH_HZ], eax
.done_ok:
    mov dword [r12 + ED_VALID], 1
    xor eax, eax
    jmp .ret
.e3:
    mov eax, -3
    jmp .ret
.e2:
    mov eax, -2
    jmp .ret
.e1:
    mov eax, -1
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fedid_decode

pic_noexec_stack

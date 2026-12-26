; fermi_disp_aux_p2b.inc - fdp_aux_xfer retry loop & finish

.retry_l:
    cmp dword [rsp + 48], 16
    jge .after_retry
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, [rsp + 36]
    or edx, 0x80000000
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, [rsp + 36]
    call PLT.fermi_disp_wr32
    cmp dword [rsp + 48], 0
    je .no_rwait
    mov edi, 400
    call PLT.usleep
.no_rwait:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, [rsp + 36]
    or edx, 0x00010000
    call PLT.fermi_disp_wr32
    xor r15d, r15d
.poll_l:
    cmp r15d, 400
    jge .poll_done
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    call aux_rd
    test eax, 0x00010000
    jz .poll_done
    mov edi, 5
    call PLT.usleep
    inc r15d
    jmp .poll_l
.poll_done:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E8]
    call aux_rd
    mov [rsp + 40], eax         ; st
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E8]
    mov edx, eax
    call PLT.fermi_disp_wr32
    mov eax, [rsp + 40]
    test eax, 0x000F0F00
    jnz .chk_err
    mov dword [rsp + 44], 0
    jmp .after_retry
.chk_err:
    mov edx, eax
    and edx, 0x000F0000
    cmp edx, 0x00020000
    je .retry_next
    cmp edx, 0x00080000
    je .retry_next
    test eax, 0x100
    jnz .retry_next
    mov dword [rsp + 44], -4
    jmp .after_retry
.retry_next:
    inc dword [rsp + 48]
    jmp .retry_l
.after_retry:
    cmp dword [rsp + 44], 0
    jne .finish
    test dword [rsp + 16], 1
    jz .finish
    cmp qword [rsp + 24], 0
    je .finish
    cmp dword [rsp + 32], 0
    je .finish
    xor r15d, r15d
.rx_l:
    cmp r15d, 4
    jae .rx_cp
    mov rdi, rbx
    lea esi, [r13d + r15d*4 + 0x00E4D0]
    call aux_rd
    mov [rsp + r15*4], eax
    inc r15d
    jmp .rx_l
.rx_cp:
    mov rdi, [rsp + 24]
    mov rsi, rsp
    mov edx, [rsp + 32]
    call PLT.memcpy
.finish:
    test r14, r14
    jz .no_so
    mov eax, [rsp + 40]
    mov [r14], eax
.no_so:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, 0x00310000
    xor ecx, ecx
    call aux_msk
    mov eax, [rsp + 44]
    jmp .ret
.err1:
    mov eax, -1
.ret:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_aux_xfer

include 'fermi_disp_aux_p3.inc'

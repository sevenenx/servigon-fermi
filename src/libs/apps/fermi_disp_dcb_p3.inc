; fermi_disp_dcb_p3.inc - fdcb_parse_vbios tail + fedid_decode

.parse_conns:
    mov eax, [rsp + 288]             ; conn_off
    test eax, eax
    jz .parse_i2c
    lea rcx, [rax + 8]
    cmp rcx, r14
    ja .parse_i2c
    movzx r8d, byte [r15 + rax + 1]  ; ch
    movzx r9d, byte [r15 + rax + 2]  ; cn
    movzx r10d, byte [r15 + rax + 3] ; cr
    add rax, r8                      ; o = conn_off + ch
    xor ecx, ecx                     ; i = 0
.conn_loop:
    cmp ecx, r9d
    jae .parse_i2c
    mov edx, [r12 + DF_N_CONNS]
    cmp edx, FDCB_MAX_CONNS
    jae .parse_i2c
    lea rsi, [rax + r10]
    cmp rsi, r14
    ja .parse_i2c
    cmp r10d, 4
    jb .conn_rd16
    mov esi, [r15 + rax]             ; v (32-bit)
    jmp .conn_gotv
.conn_rd16:
    movzx esi, word [r15 + rax]      ; v (16-bit)
.conn_gotv:
    mov edi, esi
    and edi, 0xFF
    cmp edi, 0xFF
    je .conn_next
    mov ebx, edx
    inc edx
    mov [r12 + DF_N_CONNS], edx
    imul rbx, rbx, SZ_FDCB_CONN
    lea r8, [r12 + DF_CONNS + rbx]
    mov [r8 + DC_IDX], cl
    mov [r8 + DC_TYPE], dil
    mov edx, esi
    shr edx, 8
    and edx, 0x0F
    mov [r8 + DC_LOC], dl
    ; h = ((v>>12)&3) | (((v>>16)&3)<<2) | (((v>>24)&7)<<4)
    mov edx, esi
    shr edx, 12
    and edx, 3
    mov edi, esi
    shr edi, 14
    and edi, 0x0C
    or edx, edi
    mov edi, esi
    shr edi, 20
    and edi, 0x70
    or edx, edi
    mov [r8 + DC_HPD], dl
    mov byte [r8 + DC_HPD_GPIO], 0xFF
    lea r11, [k_hpd_fn]
    xor ebx, ebx                     ; b = 0..6
.hpd_bit:
    cmp ebx, 7
    jae .hpd_done
    bt edx, ebx
    jnc .hpd_next
    movzx edi, byte [r11 + rbx]
    movzx edi, byte [rsp + rdi]
    mov [r8 + DC_HPD_GPIO], dil
    jmp .hpd_done
.hpd_next:
    inc ebx
    jmp .hpd_bit
.hpd_done:
    mov [r8 + DC_RAW], esi
.conn_next:
    add rax, r10
    inc ecx
    jmp .conn_loop

.parse_i2c:
    mov eax, [rsp + 280]             ; i2c_off
    test eax, eax
    jz .ok_free
    lea rcx, [rax + 8]
    cmp rcx, r14
    ja .ok_free
    movzx r8d, byte [r15 + rax + 1]  ; ih
    movzx r9d, byte [r15 + rax + 2]  ; in
    movzx r10d, byte [r15 + rax + 3] ; ir
    add rax, r8                      ; o = i2c_off + ih
    xor ecx, ecx                     ; i = 0
.i2c_loop:
    cmp ecx, r9d
    jae .ok_free
    mov edx, [r12 + DF_N_I2C]
    cmp edx, FDCB_MAX_I2C
    jae .ok_free
    lea rsi, [rax + 4]
    cmp rsi, r14
    ja .ok_free
    mov esi, [r15 + rax]             ; v
    mov edi, esi
    shr edi, 24
    cmp edi, 0xFF
    je .i2c_next
    mov ebx, edx
    inc edx
    mov [r12 + DF_N_I2C], edx
    shl rbx, 3                       ; * 8 (SZ_FDCB_I2C)
    lea r8, [r12 + DF_I2CS + rbx]
    mov [r8 + DI_IDX], cl
    mov [r8 + DI_ACCESS], dil
    mov [r8 + DI_RD_PORT], sil
    mov edx, esi
    shr edx, 8
    mov [r8 + DI_WR_PORT], dl
    mov [r8 + DI_RAW], esi
.i2c_next:
    add rax, r10
    inc ecx
    jmp .i2c_loop

.ok_free:
    mov rdi, r15
    call PLT.free
    xor eax, eax
    jmp .ret
.err6:
    mov rdi, r15
    call PLT.free
    mov eax, -6
    jmp .ret
.err5:
    mov rdi, r15
    call PLT.free
    mov eax, -5
    jmp .ret
.err4:
    mov rdi, r13
    call PLT.fclose
    mov eax, -4
    jmp .ret
.err3:
    mov rdi, r13
    call PLT.fclose
    mov eax, -3
    jmp .ret
.err2:
    mov eax, -2
    jmp .ret
.err1:
    mov eax, -1
.ret:
    add rsp, 312
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdcb_parse_vbios

include 'fermi_disp_dcb_p4.inc'

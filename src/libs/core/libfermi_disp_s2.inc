.blk:
    lea rax, [rsp + 16]
    mov [rsp], rax
    mov rdi, rbx
    mov esi, r12d
    mov edx, 5
    mov eax, 1
    cmp r14d, 7
    cmove edx, eax
    mov ecx, 0x50
    mov eax, r14d
    shl eax, 4
    lea r8, [r13 + rax]
    mov r9d, 16
    call fermi_disp_dp_aux
    test eax, eax
    jnz .eio
    test dword [rsp + 16], 0x000F0F00
    jnz .enodev
    inc r14d
    cmp r14d, 8
    jb .blk
    mov rax, [r13]
    lea rcx, [k_edid_hdr]
    cmp rax, [rcx]
    jne .enodata
    xor eax, eax
    xor ecx, ecx
.sum:
    add al, [r13 + rcx]
    inc ecx
    cmp ecx, 128
    jb .sum
    test al, al
    jnz .ebadmsg
    xor eax, eax
    jmp .ret
.ei: mov eax, -EINVAL
    jmp .ret
.eio: mov eax, -EIO
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.enodata: mov eax, -ENODATA
    jmp .ret
.ebadmsg: mov eax, -EBADMSG
.ret:
    add rsp, 32
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_disp_aux_edid

pic_noexec_stack

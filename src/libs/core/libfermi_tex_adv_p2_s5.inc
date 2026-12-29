.tm_ok:
    mov r9d, eax                ; tm
    mov r8d, [r12 + OFF_3D_NTIC]
    inc dword [r12 + OFF_3D_NTIC]
    mov eax, 0x2C692488
    mov ecx, 0x3A4BFFCF
    cmp dword [rbp + 16], 0     ; is_r32f
    cmovnz eax, ecx
    mov [rsp], eax
    mov [rsp + 4], r13d
    mov rax, r13
    shr rax, 32
    and eax, 0xFF
    and r9d, 0xF0
    shl r9d, 18
    or eax, r9d
    or eax, 0xD0004000
    mov [rsp + 8], eax
    mov dword [rsp + 12], 0x00300000
    mov eax, r14d
    or eax, 0x80000000
    mov [rsp + 16], eax
    mov eax, r15d
    or eax, 0x00010000
    mov [rsp + 20], eax
    mov dword [rsp + 24], 0x03000000
    mov dword [rsp + 28], 0
    mov eax, 0x92
    cmp dword [rbp + 24], 0     ; is_shadow_cmp
    je .no_sh
    or eax, 0x0E00
.no_sh:
    mov [rsp + 32], eax
    mov eax, 0x51
    mov ecx, 0x62
    cmp dword [rbp + 32], 0     ; linear_filter
    cmovnz eax, ecx
    mov [rsp + 36], eax
    mov qword [rsp + 40], 0
    mov qword [rsp + 48], 0
    mov qword [rsp + 56], 0
    mov [rsp + 64], r8
    mov rdi, rbx
    mov esi, r8d
    mov rdx, rsp
    lea rcx, [rsp + 32]
    call write_tic_tsc
    mov r8, [rsp + 64]
    test eax, eax
    jnz .ret
    mov rcx, [rbp + 40]         ; slot_out*
    test rcx, rcx
    jz .ret
    mov [rcx], r8d
.ret:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_tex_create_rt_view

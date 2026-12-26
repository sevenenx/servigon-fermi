plfunc vdp_vsGet
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rax, [g_vdp]
    test rax, rax
    jz .bh
    test edi, edi
    jz .bh
    cmp edi, FVDP_MAX
    jae .bh
    imul r8, rdi, SZ_FSURF
    lea rbx, [rax + FD_VSURF + r8]
    cmp dword [rbx + FS_USED], 0
    je .bh
    mov r12, rdx
    mov r13, rcx
    cmp dword [rbx + FS_ISGTT], 0
    jne .cp
    mov rdi, [rax + FD_GPU]
    mov rsi, [rbx + FS_VA]
    mov rdx, [rbx + FS_CPU]
    mov rcx, [rbx + FS_SIZE]
    call PLT.fermi_read
.cp: xor r14d, r14d
.yl: cmp r14d, [rbx + FS_H]
    jae .uv
    mov eax, [r13]
    imul rax, r14
    mov rdi, [r12]
    add rdi, rax
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    mov rsi, [rbx + FS_CPU]
    add rsi, rax
    mov edx, [rbx + FS_W]
    call PLT.memcpy
    inc r14d
    jmp .yl
.uv: mov eax, [rbx + FS_STRIDE]
    imul eax, [rbx + FS_H]
    mov r15, [rbx + FS_CPU]
    add r15, rax
    xor r14d, r14d
.uvl: mov eax, [rbx + FS_H]
    shr eax, 1
    cmp r14d, eax
    jae .ok
    mov eax, [r13 + 4]
    imul rax, r14
    mov rdi, [r12 + 8]
    add rdi, rax
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    lea rsi, [r15 + rax]
    mov edx, [rbx + FS_W]
    call PLT.memcpy
    inc r14d
    jmp .uvl
.ok: xor eax, eax
    jmp .ret
.bh: mov eax, VDP_BAD_H
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_vsGet

plfunc vdp_osCreate
    mov rax, [g_vdp]
    lea rdi, [rax + FD_OSURF]
    mov esi, edx
    mov edx, ecx
    mov ecx, 1
    call vdp_alloc_s
    pret
pendfunc vdp_osCreate

plfunc vdp_osDestroy
    mov rax, [g_vdp]
    test rax, rax
    jz .o
    cmp edi, FVDP_MAX
    jae .o
    imul rcx, rdi, SZ_FSURF
    lea rdi, [rax + FD_OSURF + rcx]
    call vdp_free_s
.o: xor eax, eax
    pret
pendfunc vdp_osDestroy

plfunc vdp_osGet
    push rbx
    push r12
    push r13
    push r14
    mov rax, [g_vdp]
    test rax, rax
    jz .bh
    test edi, edi
    jz .bh
    cmp edi, FVDP_MAX
    jae .bh
    imul r8, rdi, SZ_FSURF
    lea rbx, [rax + FD_OSURF + r8]
    cmp dword [rbx + FS_USED], 0
    je .bh
    mov r12, rdx                ; dst
    mov r13, rcx                ; pitches
    cmp dword [rbx + FS_ISGTT], 0
    jne .cp
    mov rdi, [rax + FD_GPU]
    mov rsi, [rbx + FS_VA]
    mov rdx, [rbx + FS_CPU]
    mov rcx, [rbx + FS_SIZE]
    call PLT.fermi_read
.cp: xor r14d, r14d
.l: cmp r14d, [rbx + FS_H]
    jae .ok
    mov eax, [r13]
    imul rax, r14
    mov rdi, [r12]
    add rdi, rax
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    mov rsi, [rbx + FS_CPU]
    add rsi, rax
    mov edx, [rbx + FS_W]
    shl edx, 2
    call PLT.memcpy
    inc r14d
    jmp .l
.ok: xor eax, eax
    jmp .ret
.bh: mov eax, VDP_BAD_H
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_osGet


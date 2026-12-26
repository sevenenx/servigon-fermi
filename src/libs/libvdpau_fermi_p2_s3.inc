plfunc vdp_osPut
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
    mov r12, rsi                ; src
    mov r13, rdx                ; pitches
    xor r14d, r14d
.l: cmp r14d, [rbx + FS_H]
    jae .fl
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    mov rdi, [rbx + FS_CPU]
    add rdi, rax
    mov eax, [r13]
    imul rax, r14
    mov rsi, [r12]
    add rsi, rax
    mov edx, [rbx + FS_W]
    shl edx, 2
    call PLT.memcpy
    inc r14d
    jmp .l
.fl: cmp dword [rbx + FS_ISGTT], 0
    jne .ok
    mov rax, [g_vdp]
    mov rdi, [rax + FD_GPU]
    mov rsi, [rbx + FS_VA]
    mov rdx, [rbx + FS_CPU]
    mov rcx, [rbx + FS_SIZE]
    call PLT.fermi_write
.ok: xor eax, eax
    jmp .ret
.bh: mov eax, VDP_BAD_H
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_osPut

plfunc vdp_decCaps
    test rdx, rdx
    jz .a
    mov dword [rdx], 1
.a: test rcx, rcx
    jz .b
    mov dword [rcx], 51
.b: test r8, r8
    jz .c
    mov dword [r8], 8192
.c: test r9, r9
    jz .d
    mov dword [r9], 1920
.d: mov rax, [rbp + 16]
    test rax, rax
    jz .o
    mov dword [rax], 1080
.o: xor eax, eax
    pret
pendfunc vdp_decCaps

plfunc vdp_vmCreate
    mov rax, [rbp + 16]
    mov dword [rax], 1
    xor eax, eax
    pret
pendfunc vdp_vmCreate

plfunc vdp_vmDestroy
    xor eax, eax
    pret
pendfunc vdp_vmDestroy

; _vmRender: cur=[rbp+16] (7th arg!), dst=[rbp+48] (11th arg!)
plfunc vdp_vmRender
    push rbx
    sub rsp, 120
    mov rbx, [g_vdp]
    test rbx, rbx
    jz .bh
    mov eax, [rbp + 16]         ; cur
    mov ecx, [rbp + 48]         ; dst
    test eax, eax
    jz .bh
    cmp eax, FVDP_MAX
    jae .bh
    test ecx, ecx
    jz .bh
    cmp ecx, FVDP_MAX
    jae .bh
    imul rax, rax, SZ_FSURF
    lea rsi, [rbx + FD_VSURF + rax]
    imul rcx, rcx, SZ_FSURF
    lea rdx, [rbx + FD_OSURF + rcx]
    mov rax, [rsi + FS_VA]
    mov [rsp + 64], rax
    mov r8d, [rsi + FS_STRIDE]
    imul r8d, [rsi + FS_H]
    add rax, r8
    mov [rsp + 72], rax
    mov rax, [rdx + FS_VA]
    mov [rsp + 80], rax
    mov r8d, [rdx + FS_W]
    mov r9d, [rdx + FS_H]
    mov [rsp + 88], r8d
    mov [rsp + 92], r9d
    mov eax, [rsi + FS_STRIDE]
    mov [rsp + 96], eax
    mov [rsp + 100], eax
    mov eax, [rdx + FS_STRIDE]
    mov [rsp + 104], eax
    mov dword [rsp + 108], 0
    mov edx, r8d
    shr edx, 2
    add edx, 31
    shr edx, 5
    mov ecx, r9d
    shr ecx, 1
    add ecx, 3
    shr ecx, 2
    mov qword [rsp], 4
    mov qword [rsp + 8], 1
    mov qword [rsp + 16], 32
    mov qword [rsp + 24], 0
    lea rax, [rsp + 64]
    mov [rsp + 32], rax
    mov qword [rsp + 40], 48
    mov qword [rsp + 48], 0
    mov qword [rsp + 56], 0
    mov rdi, [rbx + FD_GPU]
    mov esi, [rbx + FD_KNV2RGB]
    mov r8d, 1
    mov r9d, 32
    call PLT.fermi_launch
    mov rdi, [rbx + FD_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor eax, eax
    jmp .ret
.bh: mov eax, VDP_BAD_H
.ret:
    add rsp, 120
    pop rbx
    pret
pendfunc vdp_vmRender


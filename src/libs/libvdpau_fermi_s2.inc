plfunc vdp_alloc_s
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12, [g_vdp]
    test r12, r12
    jz .badh
    mov r13, r8                 ; out*
    mov r14d, ecx               ; is_rgb
    mov r15d, 1
.find:
    imul rax, r15, SZ_FSURF
    cmp dword [rdi + rax + FS_USED], 0
    je .got
    inc r15d
    cmp r15d, FVDP_MAX
    jb .find
    mov eax, VDP_RES
    jmp .ret
.got:
    lea rbx, [rdi + rax]
    push rsi
    push rdx
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_FSURF / 8
    rep stosq
    pop rdx
    pop rsi
    mov dword [rbx + FS_USED], 1
    lea eax, [rsi + 3]
    and eax, -4
    mov [rbx + FS_W], eax
    lea ecx, [rdx + 1]
    and ecx, -2
    mov [rbx + FS_H], ecx
    test r14d, r14d
    jz .nv12
    shl eax, 2
    mov [rbx + FS_STRIDE], eax
    imul rax, rcx
    jmp .do_al
.nv12:
    mov [rbx + FS_STRIDE], eax
    imul rax, rcx
    mov rdx, rax
    shr rdx, 1
    add rax, rdx
.do_al:
    mov [rbx + FS_SIZE], rax
    add rax, 4095
    and rax, -4096
    mov r14, rax                ; asz
    mov rdi, [r12 + FD_GPU]
    mov rsi, r14
    lea rdx, [rbx + FS_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .vram
    mov dword [rbx + FS_ISGTT], 1
    mov rax, [rbx + FS_GTT + GTT_VA]
    mov [rbx + FS_VA], rax
    mov rax, [rbx + FS_GTT + GTT_CPU]
    mov [rbx + FS_CPU], rax
    jmp .done
.vram:
    mov rdi, [r12 + FD_GPU]
    mov rsi, r14
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + FS_VA], rax
    mov edi, 1
    mov rsi, r14
    call PLT.calloc
    mov [rbx + FS_CPU], rax
.done:
    mov [r13], r15d
    xor eax, eax
    jmp .ret
.badh: mov eax, VDP_BAD_H
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_alloc_s

include 'libvdpau_fermi_p2.inc'
pic_noexec_stack

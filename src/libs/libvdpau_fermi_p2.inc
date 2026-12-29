; libvdpau_fermi_p2.inc - VDPAU Surface Ops, VideoMixer, GPA & Entrypoint

plfunc vdp_free_s
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .d
    cmp dword [rdi + FS_USED], 0
    je .d
    mov rax, [g_vdp]
    test rax, rax
    jz .d
    mov rbx, rdi
    cmp dword [rbx + FS_ISGTT], 0
    je .fr_v
    mov rdi, [rax + FD_GPU]
    lea rsi, [rbx + FS_GTT]
    call PLT.fermi_gtt_free
    jmp .zero
.fr_v:
    mov rdi, [rax + FD_GPU]
    mov rsi, [rbx + FS_VA]
    call PLT.fermi_free
    mov rdi, [rbx + FS_CPU]
    call PLT.free
.zero:
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_FSURF / 8
    rep stosq
.d: add rsp, 8
    pop rbx
    pret
pendfunc vdp_free_s

plfunc vdp_getErrStr
    lea rax, [k_ok]
    lea rcx, [k_err]
    test edi, edi
    cmovnz rax, rcx
    pret
pendfunc vdp_getErrStr

plfunc vdp_getApiVer
    test rdi, rdi
    jz .o
    mov dword [rdi], 1
.o: xor eax, eax
    pret
pendfunc vdp_getApiVer

plfunc vdp_getInfoStr
    test rdi, rdi
    jz .o
    lea rax, [k_info]
    mov [rdi], rax
.o: xor eax, eax
    pret
pendfunc vdp_getInfoStr

plfunc vdp_devDestroy
    push rbx
    push r12
    mov rbx, [g_vdp]
    test rbx, rbx
    jz .o
    mov r12d, 1
.l: imul rax, r12, SZ_FSURF
    lea rdi, [rbx + FD_VSURF + rax]
    call vdp_free_s
    imul rax, r12, SZ_FSURF
    lea rdi, [rbx + FD_OSURF + rax]
    call vdp_free_s
    inc r12d
    cmp r12d, FVDP_MAX
    jb .l
    mov rdi, [rbx + FD_GPU]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
    mov qword [g_vdp], 0
.o: xor eax, eax
    pop r12
    pop rbx
    pret
pendfunc vdp_devDestroy

plfunc vdp_vsCreate
    mov rax, [g_vdp]
    lea rdi, [rax + FD_VSURF]
    mov esi, edx                ; w
    mov edx, ecx                ; h
    xor ecx, ecx                ; is_rgb = 0
    call vdp_alloc_s
    pret
pendfunc vdp_vsCreate

plfunc vdp_vsDestroy
    mov rax, [g_vdp]
    test rax, rax
    jz .o
    cmp edi, FVDP_MAX
    jae .o
    imul rcx, rdi, SZ_FSURF
    lea rdi, [rax + FD_VSURF + rcx]
    call vdp_free_s
.o: xor eax, eax
    pret
pendfunc vdp_vsDestroy

plfunc vdp_vsPut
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
    mov r12, rdx                ; planes
    mov r13, rcx                ; pitches
    xor r14d, r14d              ; y
.yl: cmp r14d, [rbx + FS_H]
    jae .uv
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    mov rdi, [rbx + FS_CPU]
    add rdi, rax
    mov eax, [r13]
    imul rax, r14
    mov rsi, [r12]
    add rsi, rax
    mov edx, [rbx + FS_W]
    call PLT.memcpy
    inc r14d
    jmp .yl
.uv: mov eax, [rbx + FS_STRIDE]
    imul eax, [rbx + FS_H]
    mov r15, [rbx + FS_CPU]
    add r15, rax                ; dst_uv
    xor r14d, r14d
.uvl: mov eax, [rbx + FS_H]
    shr eax, 1
    cmp r14d, eax
    jae .fl
    mov eax, [rbx + FS_STRIDE]
    imul rax, r14
    lea rdi, [r15 + rax]
    mov eax, [r13 + 4]
    imul rax, r14
    mov rsi, [r12 + 8]
    add rsi, rax
    mov edx, [rbx + FS_W]
    call PLT.memcpy
    inc r14d
    jmp .uvl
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
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_vsPut


include 'libvdpau_fermi_p2_s2.inc'
include 'libvdpau_fermi_p2_s3.inc'
include 'libvdpau_fermi_p2_s4.inc'

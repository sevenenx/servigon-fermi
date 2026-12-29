; libva_fermi_drv_p2.inc - VA Surfaces, Export DMA-BUF, Terminate & __vaDriverInit

plfunc va_mkSurfs2
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [rsp]=n, [rsp+8]=out, [rsp+16]=is_rgb, [rsp+24]=id, [rsp+32]=asz
    mov rbx, [rdi + OFF_VAC_DRV]
    xor eax, eax
    cmp esi, VA_RT_FORMAT_RGB32
    sete al
    mov [rsp + 16], eax         ; is_rgb
    mov r12d, edx               ; w
    mov r13d, ecx               ; h
    mov [rsp + 8], r8           ; out
    mov [rsp], r9d              ; n
    xor r14d, r14d              ; i = 0
.loop:
    cmp r14d, [rsp]
    jae .ok
    mov ecx, 1
.find:
    imul rax, rcx, SZ_VSURF
    cmp dword [rbx + VD_SURFS + rax + VS_USED], 0
    je .got
    inc ecx
    cmp ecx, FVA_MAX_SURF
    jb .find
    mov eax, VA_STATUS_ERR_ALLOC
    jmp .ret
.got:
    mov [rsp + 24], rcx
    lea r15, [rbx + VD_SURFS + rax]
    mov rdi, r15
    xor eax, eax
    mov ecx, SZ_VSURF / 8
    rep stosq
    mov dword [r15 + VS_USED], 1
    lea eax, [r12 + 3]
    and eax, -4
    mov [r15 + VS_W], eax
    lea edx, [r13 + 1]
    and edx, -2
    mov [r15 + VS_H], edx
    cmp dword [rsp + 16], 0     ; is_rgb
    je .nv12
    mov dword [r15 + VS_FOURCC], VA_FOURCC_BGRX
    lea ecx, [rax*4]
    mov [r15 + VS_STRIDE], ecx
    imul rcx, rdx
    jmp .alloc
.nv12:
    mov dword [r15 + VS_FOURCC], VA_FOURCC_NV12
    mov [r15 + VS_STRIDE], eax
    imul rax, rdx
    mov rcx, rax
    shr rcx, 1
    add rcx, rax
.alloc:
    mov [r15 + VS_SIZE], rcx
    add rcx, 4095
    and rcx, -4096              ; asz
    mov [rsp + 32], rcx
    mov rdi, [rbx + VD_GPU]
    mov rsi, rcx
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r15 + VS_GPUVA], rax
    mov rsi, [rsp + 32]         ; asz
    mov edi, 1
    call PLT.calloc
    mov [r15 + VS_CPU], rax
    mov rcx, [rsp + 24]         ; id
    mov rax, [rsp + 8]
    mov [rax + r14*4], ecx
    inc r14d
    jmp .loop
.ok:
    xor eax, eax
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc va_mkSurfs2

plfunc va_mkSurfs
    ; (c, w, h, fmt, n, out) -> mkSurfs2(c, fmt, w, h, out, n, 0, 0)
    mov eax, esi                ; w
    mov esi, ecx                ; fmt
    mov ecx, edx                ; h
    mov edx, eax                ; w
    mov eax, r8d                ; n
    mov r8, r9                  ; out
    mov r9d, eax                ; n
    call va_mkSurfs2
    pret
pendfunc va_mkSurfs

plfunc va_rmSurfs
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 16
    mov rbx, [rdi + OFF_VAC_DRV]
    mov r12, rsi                ; ids
    mov r13d, edx               ; n
    xor r14d, r14d
.l: cmp r14d, r13d
    jge .ok
    mov eax, [r12 + r14*4]
    test eax, eax
    jz .nx
    cmp eax, FVA_MAX_SURF
    jae .nx
    imul rax, rax, SZ_VSURF
    lea rsi, [rbx + VD_SURFS + rax]
    cmp dword [rsi + VS_USED], 0
    je .nx
    mov [rsp], rsi
    cmp dword [rsi + VS_ISGTT], 0
    je .fr_v
    mov rdi, [rbx + VD_GPU]
    add rsi, VS_GTT
    call PLT.fermi_gtt_free
.fr_v:
    mov rsi, [rsp]
    mov rsi, [rsi + VS_GPUVA]
    test rsi, rsi
    jz .fr_c
    mov rdi, [rbx + VD_GPU]
    call PLT.fermi_free
.fr_c:
    mov rdi, [rsp]
    mov rdi, [rdi + VS_CPU]
    call PLT.free
    mov rdi, [rsp]
    xor eax, eax
    mov ecx, SZ_VSURF / 8
    rep stosq
.nx: inc r14d
    jmp .l
.ok: xor eax, eax
    add rsp, 16
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc va_rmSurfs

plfunc va_mkCtx
    mov rax, [rbp + 24]         ; 8th arg = out*
    mov dword [rax], 1
    xor eax, eax
    pret
pendfunc va_mkCtx

plfunc va_syncS
    mov rax, [rdi + OFF_VAC_DRV]
    mov rdi, [rax + VD_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor eax, eax
    pret
pendfunc va_syncS

plfunc va_qStat
    test rdx, rdx
    jz .o
    mov dword [rdx], VA_SURFACE_READY
.o: xor eax, eax
    pret
pendfunc va_qStat


include 'libva_fermi_drv_p2_s2.inc'
include 'libva_fermi_drv_p2_s3.inc'
include 'libva_fermi_drv_p2_s4.inc'

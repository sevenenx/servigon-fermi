pfunc __vaDriverInit_1_20
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 264                ; [rsp]=cos_t[64](256B) + 8B
    mov r12, rdi                ; ctx
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .hs
    lea rax, [k_def_sock]
.hs: mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .eop
    mov r13, rax                ; gpu
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jnz .hd
    lea rax, [k_def_sdir]
.hd: mov r14, rax               ; sdir
    mov rdi, r13
    mov esi, 2
    call PLT.fermi_boost
    mov edi, 1
    mov esi, SZ_VDRV
    call PLT.calloc
    test rax, rax
    jz .ealloc
    mov rbx, rax                ; d
    mov [rbx + VD_GPU], r13
    mov rdi, r13
    mov rsi, r14
    lea rdx, [k_knv2rgb]
    lea rcx, [rbx + VD_KNV2RGB]
    call va_load_k
    test eax, eax
    jnz .efail
    mov rdi, r13
    mov rsi, r14
    lea rdx, [k_krgb2nv]
    lea rcx, [rbx + VD_KRGB2NV]
    call va_load_k
    test eax, eax
    jnz .efail
    mov rdi, r13
    mov rsi, r14
    lea rdx, [k_kidct]
    lea rcx, [rbx + VD_KIDCT]
    call va_load_k
    test eax, eax
    jnz .efail
    mov rdi, r13
    mov rsi, r14
    lea rdx, [k_kdeint]
    lea rcx, [rbx + VD_KDEINT]
    call va_load_k
    test eax, eax
    jnz .efail
    ; Build 8x8 DCT-II cos table
    xor r14d, r14d              ; k = 0..7
.ck: xor r15d, r15d             ; n = 0..7
.cn: lea eax, [r15*2 + 1]
    imul eax, r14d
    cvtsi2sd xmm0, eax
    mulsd xmm0, [k_pi_16]
    call PLT.cos
    movsd xmm1, [k_half]
    test r14d, r14d
    jnz .sc
    movsd xmm1, [k_c0]
.sc: mulsd xmm0, xmm1
    cvtsd2ss xmm0, xmm0
    mov eax, r14d
    shl eax, 3
    add eax, r15d
    movss [rsp + rax*4], xmm0
    inc r15d
    cmp r15d, 8
    jb .cn
    inc r14d
    cmp r14d, 8
    jb .ck
    mov rdi, r13
    mov esi, 256
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + VD_COSVA], rax
    mov rdi, r13
    mov rsi, rax
    mov rdx, rsp
    mov ecx, 256
    call PLT.fermi_write
    mov [r12 + OFF_VAC_DRV], rbx
    mov dword [r12 + OFF_VAC_VMAJ], 1
    mov dword [r12 + OFF_VAC_VMAJ + 4], 20
    mov dword [r12 + OFF_VAC_VMAJ + 8], 5
    mov dword [r12 + OFF_VAC_VMAJ + 12], 3
    mov dword [r12 + OFF_VAC_VMAJ + 16], 8
    mov dword [r12 + OFF_VAC_VMAJ + 20], 2
    mov dword [r12 + OFF_VAC_VMAJ + 24], 1
    mov dword [r12 + OFF_VAC_VMAJ + 28], 1
    lea rax, [k_vendor]
    mov [r12 + OFF_VAC_VEND], rax
    mov r15, [r12 + OFF_VAC_VT] ; vtable
    lea rax, [va_term]
    mov [r15 + 0x00], rax
    lea rax, [va_qProfiles]
    mov [r15 + 0x08], rax
    lea rax, [va_qEntry]
    mov [r15 + 0x10], rax
    lea rax, [va_getCfgA]
    mov [r15 + 0x18], rax
    lea rax, [va_mkCfg]
    mov [r15 + 0x20], rax
    lea rax, [va_stubOk]
    mov [r15 + 0x28], rax
    lea rax, [va_qCfgA]
    mov [r15 + 0x30], rax
    lea rax, [va_mkSurfs]
    mov [r15 + 0x38], rax
    lea rax, [va_rmSurfs]
    mov [r15 + 0x40], rax
    lea rax, [va_mkCtx]
    mov [r15 + 0x48], rax
    lea rax, [va_stubOk]
    mov [r15 + 0x50], rax
    mov rax, [GOT.fva_mk_buf]
    mov [r15 + 0x58], rax
    lea rax, [va_stubOk]
    mov [r15 + 0x60], rax
    mov rax, [GOT.fva_map_buf]
    mov [r15 + 0x68], rax
    mov rax, [GOT.fva_unmap_buf]
    mov [r15 + 0x70], rax
    mov rax, [GOT.fva_rm_buf]
    mov [r15 + 0x78], rax
    mov rax, [GOT.fva_beg_pic]
    mov [r15 + 0x80], rax
    mov rax, [GOT.fva_ren_pic]
    mov [r15 + 0x88], rax
    mov rax, [GOT.fva_end_pic]
    mov [r15 + 0x90], rax
    lea rax, [va_syncS]
    mov [r15 + 0x98], rax
    lea rax, [va_qStat]
    mov [r15 + 0xA0], rax
    mov rax, [GOT.fva_q_img_fmt]
    mov [r15 + 0xB8], rax
    mov rax, [GOT.fva_mk_img]
    mov [r15 + 0xC0], rax
    mov rax, [GOT.fva_der_img]
    mov [r15 + 0xC8], rax
    mov rax, [GOT.fva_rm_buf]
    mov [r15 + 0xD0], rax
    lea rax, [va_stubOk]
    mov [r15 + 0xD8], rax
    mov rax, [GOT.fva_get_img]
    mov [r15 + 0xE0], rax
    mov rax, [GOT.fva_put_img]
    mov [r15 + 0xE8], rax
    lea rax, [va_qZero4]
    mov [r15 + 0xF0], rax
    lea rax, [va_stubOk]
    mov [r15 + 0xF8], rax
    mov [r15 + 0x100], rax
    mov [r15 + 0x108], rax
    mov [r15 + 0x110], rax
    mov [r15 + 0x118], rax
    mov [r15 + 0x120], rax
    mov [r15 + 0x128], rax
    lea rax, [va_qZero3]
    mov [r15 + 0x130], rax
    lea rax, [va_stubOk]
    mov [r15 + 0x138], rax
    mov [r15 + 0x140], rax
    lea rax, [va_mkSurfs2]
    mov [r15 + 0x168], rax
    lea rax, [va_qZero4]
    mov [r15 + 0x170], rax
    lea rax, [va_expSurf]

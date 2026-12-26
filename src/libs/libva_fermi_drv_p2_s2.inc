plfunc va_qZero4
    test rcx, rcx
    jz .o
    mov dword [rcx], 0
.o: xor eax, eax
    pret
pendfunc va_qZero4

plfunc va_qZero3
    test rdx, rdx
    jz .o
    mov dword [rdx], 0
.o: xor eax, eax
    pret
pendfunc va_qZero3

plfunc va_stubOk
    xor eax, eax
    pret
pendfunc va_stubOk

plfunc va_expSurf
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .epar
    cmp esi, FVA_MAX_SURF
    jae .epar
    test r8, r8
    jz .epar
    imul rax, rsi, SZ_VSURF
    lea r12, [rbx + VD_SURFS + rax]
    cmp dword [r12 + VS_USED], 0
    je .epar
    mov r13, r8                 ; desc
    mov rdi, rbx
    mov rsi, r12
    call PLT.fva_materialize_deint
    cmp dword [r12 + VS_ISGTT], 0
    jne .dma
    mov rsi, [r12 + VS_SIZE]
    add rsi, 4095
    and rsi, -4096
    mov rdi, [rbx + VD_GPU]
    lea rdx, [r12 + VS_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .eop
    mov dword [r12 + VS_ISGTT], 1
.dma:
    mov rdi, [rbx + VD_GPU]
    mov rsi, [r12 + VS_GPUVA]
    mov rdx, [r12 + VS_GTT + GTT_VA]
    mov rcx, [r12 + VS_SIZE]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    mov rdi, r13
    xor eax, eax
    mov ecx, SZ_VAPRIME / 8
    rep stosq
    mov eax, [r12 + VS_FOURCC]
    mov [r13], eax
    mov ecx, [r12 + VS_W]
    mov [r13 + 4], ecx
    mov ecx, [r12 + VS_H]
    mov [r13 + 8], ecx
    mov dword [r13 + 12], 1     ; num_objects
    mov edi, [r12 + VS_GTT + GTT_FD]
    mov eax, -1
    test edi, edi
    js .fd_s
    call PLT.dup
.fd_s:
    mov [r13 + OFF_VAP_OBJ], eax
    mov ecx, [r12 + VS_SIZE]
    mov [r13 + OFF_VAP_OBJ + 4], ecx
    mov dword [r13 + OFF_VAP_NLAY], 1
    mov ecx, [r12 + VS_FOURCC]
    mov [r13 + OFF_VAP_LAY], ecx
    mov edx, 1
    mov esi, 2
    cmp ecx, VA_FOURCC_NV12
    cmove edx, esi
    mov [r13 + OFF_VAP_LAY + 4], edx
    mov ecx, [r12 + VS_STRIDE]
    mov [r13 + OFF_VAP_LAY + 40], ecx
    mov [r13 + OFF_VAP_LAY + 44], ecx
    imul ecx, [r12 + VS_H]
    mov [r13 + OFF_VAP_LAY + 28], ecx
    test eax, eax
    js .eop
    xor eax, eax
    jmp .ret
.epar: mov eax, VA_STATUS_ERR_PARAM
    jmp .ret
.eop: mov eax, VA_STATUS_ERR_OP
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc va_expSurf

plfunc va_term
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12, rdi                ; ctx
    mov rbx, [rdi + OFF_VAC_DRV]
    test rbx, rbx
    jz .ok
    mov r13d, 1
.rs: mov [rsp], r13d
    imul rax, r13, SZ_VSURF
    cmp dword [rbx + VD_SURFS + rax + VS_USED], 0
    je .rsn
    mov rdi, r12
    mov rsi, rsp
    mov edx, 1
    call va_rmSurfs
.rsn: inc r13d
    cmp r13d, FVA_MAX_SURF
    jb .rs
    mov r13d, 1
.rb: imul rax, r13, SZ_VBUF
    cmp dword [rbx + VD_BUFS + rax + VB_USED], 0
    je .rbn
    mov rdi, [rbx + VD_BUFS + rax + VB_DATA]
    call PLT.free
.rbn: inc r13d
    cmp r13d, FVA_MAX_BUF
    jb .rb
    mov rsi, [rbx + VD_COSVA]
    test rsi, rsi
    jz .fs
    mov rdi, [rbx + VD_GPU]
    call PLT.fermi_free
.fs: mov rsi, [rbx + VD_SCRVA]
    test rsi, rsi
    jz .cl
    mov rdi, [rbx + VD_GPU]
    call PLT.fermi_free
.cl: mov rdi, [rbx + VD_GPU]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
    mov qword [r12 + OFF_VAC_DRV], 0
.ok: xor eax, eax
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc va_term


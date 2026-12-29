pfunc fva_der_img
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .err
    cmp esi, FVA_MAX_SURF
    jae .err
    imul rax, rsi, SZ_VSURF
    lea r13, [r12 + VD_SURFS + rax]
    cmp dword [r13 + VS_USED], 0
    je .err
    mov r14, rdx                ; im
    sub rsp, 16
    mov [rsp + 8], rsi
    mov rdi, r14
    xor eax, eax
    mov ecx, SZ_VAIMAGE / 8
    rep stosq
    mov eax, [r13 + VS_FOURCC]
    mov [r14 + OFF_VAI_FMT], eax
    mov cx, [r13 + VS_W]
    mov [r14 + OFF_VAI_W], cx
    mov cx, [r13 + VS_H]
    mov [r14 + OFF_VAI_H], cx
    mov ecx, [r13 + VS_SIZE]
    mov [r14 + OFF_VAI_DSZ], ecx
    mov ecx, 1
    mov edx, 2
    cmp eax, VA_FOURCC_NV12
    cmove ecx, edx
    mov [r14 + OFF_VAI_NP], ecx
    mov eax, [r13 + VS_STRIDE]
    mov [r14 + OFF_VAI_P0], eax
    mov [r14 + OFF_VAI_P0 + 4], eax
    imul eax, [r13 + VS_H]
    mov [r14 + OFF_VAI_O0 + 4], eax
    lea rax, [r14 + OFF_VAI_BUF]
    mov [rsp], rax
    mov rdi, rbx
    xor esi, esi
    mov edx, VAImageBufferType
    mov ecx, 16
    mov r8d, 1
    xor r9d, r9d
    call fva_mk_buf
    mov rsi, [rsp + 8]
    add rsp, 16
    mov eax, [r14 + OFF_VAI_BUF]
    mov [r14], eax
    imul rcx, rax, SZ_VBUF
    mov [r12 + VD_BUFS + rcx + VB_SREF], esi
    xor eax, eax
    jmp .ret
.err:
    mov eax, VA_STATUS_ERR_PARAM
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_der_img

pfunc fva_put_img
    push rbx
    push r12
    push r13
    push r14
    mov rbx, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .err
    cmp esi, FVA_MAX_SURF
    jae .err
    test edx, edx
    jz .err
    cmp edx, FVA_MAX_BUF
    jae .err
    imul rax, rsi, SZ_VSURF
    lea r12, [rbx + VD_SURFS + rax]
    imul rax, rdx, SZ_VBUF
    lea r13, [rbx + VD_BUFS + rax]
    mov r14, [r13 + VB_SIZE]
    cmp r14, [r12 + VS_SIZE]
    cmova r14, [r12 + VS_SIZE]
    mov rdi, [r12 + VS_CPU]
    mov rsi, [r13 + VB_DATA]
    mov rdx, r14
    call PLT.memcpy
    cmp dword [r12 + VS_ISGTT], 0
    jne .ok
    mov rdi, [rbx + VD_GPU]
    mov rsi, [r12 + VS_GPUVA]
    mov rdx, [r13 + VB_DATA]
    mov rcx, r14
    call PLT.fermi_write
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, VA_STATUS_ERR_PARAM
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_put_img

pfunc fva_get_img
    push rbx
    push r12
    push r13
    push r14
    mov rbx, [rdi + OFF_VAC_DRV]
    imul rax, rsi, SZ_VSURF
    lea r12, [rbx + VD_SURFS + rax]
    mov eax, [rbp + 16]         ; 7th arg = iid
    imul rax, rax, SZ_VBUF
    lea r13, [rbx + VD_BUFS + rax]
    mov r14, [r13 + VB_SIZE]
    cmp r14, [r12 + VS_SIZE]
    cmova r14, [r12 + VS_SIZE]
    cmp dword [r12 + VS_ISGTT], 0
    je .rd
    mov rdi, [r13 + VB_DATA]
    mov rsi, [r12 + VS_CPU]
    mov rdx, r14
    call PLT.memcpy
    jmp .ok
.rd:
    mov rdi, [rbx + VD_GPU]
    mov rsi, [r12 + VS_GPUVA]
    mov rdx, [r13 + VB_DATA]
    mov rcx, r14
    call PLT.fermi_read
.ok:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_get_img

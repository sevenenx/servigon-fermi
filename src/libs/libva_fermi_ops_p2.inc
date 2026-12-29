; libva_fermi_ops_p2.inc - VA Buffer & Picture Render/End Ops

pfunc fva_mk_buf
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    mov r12d, edx               ; ty
    mov r13, r9                 ; data
    mov r14, [rbp + 16]         ; out*
    test r8d, r8d
    mov eax, 1
    cmovz r8d, eax
    mov ecx, ecx
    imul r8, rcx
    mov r15, r8                 ; size
    mov ecx, 1
.find:
    imul rax, rcx, SZ_VBUF
    cmp dword [rbx + VD_BUFS + rax + VB_USED], 0
    je .got
    inc ecx
    cmp ecx, FVA_MAX_BUF
    jb .find
    mov eax, VA_STATUS_ERR_ALLOC
    jmp .ret
.got:
    mov [rsp], rcx
    lea rbx, [rbx + VD_BUFS + rax]
    mov qword [rbx], 0
    mov qword [rbx + 8], 0
    mov qword [rbx + 16], 0
    mov qword [rbx + 24], 0
    mov dword [rbx + VB_USED], 1
    mov [rbx + VB_TYPE], r12d
    mov [rbx + VB_SIZE], r15
    mov rsi, r15
    test rsi, rsi
    mov eax, 16
    cmovz rsi, rax
    mov edi, 1
    call PLT.calloc
    mov [rbx + VB_DATA], rax
    test r13, r13
    jz .no_cp
    test rax, rax
    jz .no_cp
    test r15, r15
    jz .no_cp
    mov rdi, rax
    mov rsi, r13
    mov rdx, r15
    call PLT.memcpy
.no_cp:
    mov rcx, [rsp]
    mov [r14], ecx
    xor eax, eax
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_mk_buf
pfunc fva_rm_buf
    push rbx
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .ok
    cmp esi, FVA_MAX_BUF
    jae .ok
    imul rax, rsi, SZ_VBUF
    lea rbx, [rbx + VD_BUFS + rax]
    cmp dword [rbx + VB_USED], 0
    je .ok
    mov rdi, [rbx + VB_DATA]
    call PLT.free
    mov qword [rbx], 0
    mov qword [rbx + 8], 0
    mov qword [rbx + 16], 0
    mov qword [rbx + 24], 0
.ok:
    xor eax, eax
    add rsp, 8
    pop rbx
    pret
pendfunc fva_rm_buf
pfunc fva_map_buf
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .err
    cmp esi, FVA_MAX_BUF
    jae .err
    imul rax, rsi, SZ_VBUF
    lea r12, [rbx + VD_BUFS + rax]
    cmp dword [r12 + VB_USED], 0
    je .err
    mov r13, rdx                ; p**
    mov eax, [r12 + VB_SREF]
    test eax, eax
    jle .plain
    cmp eax, FVA_MAX_SURF
    jae .plain
    imul rax, rax, SZ_VSURF
    lea r12, [rbx + VD_SURFS + rax]
    mov rdi, rbx
    mov rsi, r12
    call fva_materialize_deint
    cmp dword [r12 + VS_ISGTT], 0
    je .read_cpu
    mov rdi, [rbx + VD_GPU]
    mov rsi, [r12 + VS_GPUVA]
    mov rdx, [r12 + VS_GTT + GTT_VA]
    mov rcx, [r12 + VS_SIZE]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    mov rax, [r12 + VS_GTT + GTT_CPU]
    mov [r13], rax
    xor eax, eax
    jmp .ret
.read_cpu:
    mov rdi, [rbx + VD_GPU]
    mov rsi, [r12 + VS_GPUVA]
    mov rdx, [r12 + VS_CPU]
    mov rcx, [r12 + VS_SIZE]
    call PLT.fermi_read
    mov rax, [r12 + VS_CPU]
    mov [r13], rax
    xor eax, eax
    jmp .ret
.plain:
    mov rax, [r12 + VB_DATA]
    mov [r13], rax
    xor eax, eax
    jmp .ret
.err:
    mov eax, VA_STATUS_ERR_PARAM
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_map_buf
pfunc fva_unmap_buf
    push rbx
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    test esi, esi
    jz .ok
    cmp esi, FVA_MAX_BUF
    jae .ok
    imul rax, rsi, SZ_VBUF
    mov eax, [rbx + VD_BUFS + rax + VB_SREF]
    test eax, eax
    jle .ok
    imul rax, rax, SZ_VSURF
    lea rsi, [rbx + VD_SURFS + rax]
    cmp dword [rsi + VS_ISGTT], 0
    je .wr_cpu
    mov rdi, [rbx + VD_GPU]
    mov rdx, [rsi + VS_GPUVA]
    mov rcx, [rsi + VS_SIZE]
    mov rsi, [rsi + VS_GTT + GTT_VA]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    jmp .ok
.wr_cpu:
    mov rdi, [rbx + VD_GPU]
    mov rdx, [rsi + VS_CPU]
    mov rcx, [rsi + VS_SIZE]
    mov rsi, [rsi + VS_GPUVA]
    call PLT.fermi_write
.ok:
    xor eax, eax
    add rsp, 8
    pop rbx
    pret
pendfunc fva_unmap_buf
pfunc fva_beg_pic
    mov rax, [rdi + OFF_VAC_DRV]
    mov [rax + VD_CURTGT], edx
    xor eax, eax
    pret
pendfunc fva_beg_pic

.chk_mod:
    cmp esi, GBM_BO_IMP_FD_MOD
    jne .null
    mov eax, [rdx + 16]         ; fds[0]
    mov [rsp + 8], eax
    mov eax, [rdx]
    mov [rsp + 12], eax
    mov eax, [rdx + 4]
    mov [rsp + 16], eax
    mov eax, [rdx + 32]         ; strides[0]
    mov [rsp + 20], eax
    mov r13d, [rdx + 8]         ; fmt
    mov rax, [rdx + 64]         ; modifier
    mov [rsp], rax
.chk_vals:
    cmp dword [rsp + 8], 0
    js .null
    cmp dword [rsp + 12], 0
    jz .null
    cmp dword [rsp + 16], 0
    jz .null
    mov edi, 1
    mov esi, SZ_GBM_BO
    call PLT.calloc
    test rax, rax
    jz .null
    mov rbx, rax
    mov dword [rbx], FGBM_BO_MAGIC
    mov [rbx + OFF_GB_DEV], r12
    mov eax, [rsp + 12]
    mov [rbx + OFF_GB_W], eax
    mov ecx, [rsp + 16]
    mov [rbx + OFF_GB_H], ecx
    mov edx, [rsp + 20]
    mov [rbx + OFF_GB_STR], edx
    mov edi, r13d
    call gbm_norm_fmt
    mov [rbx + OFF_GB_FMT], eax
    mov [rbx + OFF_GB_FLG], r15d
    mov rax, [rsp]
    mov [rbx + OFF_GB_MOD], rax
    mov dword [rbx + OFF_GB_IMP], 1
    mov eax, [rsp + 20]
    mov ecx, [rsp + 16]
    imul rax, rcx
    add rax, 4095
    and rax, -4096
    mov [rbx + OFF_GB_SZ], rax
    mov edi, [rsp + 8]
    call PLT.dup
    mov [rbx + OFF_GB_FD], eax
    mov edi, [r12 + 4]
    mov esi, [rsp + 8]
    lea rdx, [rbx + OFF_GB_GEM]
    call PLT.drmPrimeFDToHandle
    xor edi, edi
    mov rsi, [rbx + OFF_GB_SZ]
    mov edx, 3
    mov ecx, 1
    mov r8d, [rsp + 8]
    xor r9d, r9d
    call PLT.mmap
    cmp rax, -1
    je .done
    mov [rbx + OFF_GB_CPU], rax
.done:
    mov rax, rbx
    jmp .ret
.null:
    xor eax, eax
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc gbm_bo_import

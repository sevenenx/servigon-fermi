pfunc cuMemAllocHost
    push rbx
    push r12
    push r13
    sub rsp, 8
    cmp qword [g_fcu_cur_ctx], 0
    je .ic
    test rdi, rdi
    jz .iv
    test rsi, rsi
    jz .iv
    mov r12, rdi                ; pp
    mov r13, rsi                ; bytesize
    lea rbx, [g_pins]
    xor ecx, ecx
.find:
    cmp qword [rbx + PIN_CPU], 0
    je .found
    add rbx, SZ_PIN
    inc ecx
    cmp ecx, 64
    jb .find
    jmp .oom
.found:
    call PLT.fcu_cur_gpu
    test rax, rax
    jz .fb
    mov rdi, rax
    mov rsi, r13
    lea rdx, [rbx + PIN_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .fb
    mov dword [rbx + PIN_ISGTT], 1
    mov rax, [rbx + PIN_GTT + GTT_CPU]
    mov [rbx + PIN_CPU], rax
    mov rcx, [rbx + PIN_GTT + GTT_SIZE]
    mov [rbx + PIN_SIZE], rcx
    mov [r12], rax
    xor eax, eax
    jmp .ret
.fb:
    mov edi, 1
    mov rsi, r13
    call PLT.calloc
    test rax, rax
    jz .oom
    mov dword [rbx + PIN_ISGTT], 0
    mov [rbx + PIN_CPU], rax
    mov [rbx + PIN_SIZE], r13
    mov [r12], rax
    xor eax, eax
    jmp .ret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    jmp .ret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    jmp .ret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cuMemAllocHost

pfunc cuMemFreeHost
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .ok
    lea rbx, [g_pins]
    xor ecx, ecx
.loop:
    cmp [rbx + PIN_CPU], rdi
    je .found
    add rbx, SZ_PIN
    inc ecx
    cmp ecx, 64
    jb .loop
    mov eax, CUDA_ERROR_INVALID_VALUE
    jmp .ret
.found:
    cmp dword [rbx + PIN_ISGTT], 0
    je .free_cpu
    call PLT.fcu_cur_gpu
    mov rdi, rax
    lea rsi, [rbx + PIN_GTT]
    call PLT.fermi_gtt_free
    jmp .zero
.free_cpu:
    call PLT.free
.zero:
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_PIN / 8
    rep stosq
.ok:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuMemFreeHost

pfunc cuMemHostGetDevicePointer
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .iv
    test rsi, rsi
    jz .iv
    mov rbx, rdi
    mov rdi, rsi
    mov esi, 1
    mov rdx, rsp
    call find_pin
    test rax, rax
    jz .iv
    cmp dword [rax + PIN_ISGTT], 0
    je .iv
    mov rax, [rax + PIN_GTT + GTT_VA]
    add rax, [rsp]
    mov [rbx], rax
    xor eax, eax
    add rsp, 8
    pop rbx
    pret
.iv:
    mov eax, CUDA_ERROR_INVALID_VALUE
    add rsp, 8
    pop rbx
    pret
pendfunc cuMemHostGetDevicePointer

pfunc cuMemcpyHtoDAsync
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8                  ; [rsp]=off
    mov r12, rdi                ; dst
    mov r13, rsi                ; src
    mov r14, rdx                ; n
    mov r15, rcx                ; hStream
    call PLT.fcu_cur_gpu
    test rax, rax
    jz .ic
    mov rbx, rax
    mov rdi, r13
    mov rsi, r14
    mov rdx, rsp
    call find_pin
    test rax, rax
    jz .wr
    cmp dword [rax + PIN_ISGTT], 0
    je .wr
    mov rsi, [rax + PIN_GTT + GTT_VA]
    add rsi, [rsp]
    mov rdi, rbx
    mov rdx, r12
    mov rcx, r14
    xor r8d, r8d
    test r15, r15
    setnz r8b
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    mov ecx, CUDA_ERROR_LAUNCH_FAILED
    cmovnz eax, ecx
    jmp .ret
.wr:
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov rcx, r14
    call PLT.fermi_write
    test eax, eax
    mov ecx, CUDA_ERROR_INVALID_VALUE
    cmovnz eax, ecx
    jmp .ret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT

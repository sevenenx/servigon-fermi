; libcuda_fermi_p2.inc - Context, Memory, Module, Kernel Launch & Events

pfunc cuCtxDestroy
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .ic
    mov rbx, rdi
    cmp [g_fcu_cur_ctx], rbx
    jne .cl
    mov qword [g_fcu_cur_ctx], 0
.cl:
    mov rdi, [rbx]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
    xor eax, eax
    jmp .ret
.ic:
    mov eax, CUDA_ERROR_INVALID_CONTEXT
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuCtxDestroy

pfunc cuCtxSynchronize
    mov rdi, [g_fcu_cur_ctx]
    test rdi, rdi
    jz .ic
    mov rdi, [rdi]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    mov ecx, CUDA_ERROR_LAUNCH_FAILED
    cmovnz eax, ecx
    pret
.ic:
    mov eax, CUDA_ERROR_INVALID_CONTEXT
    pret
pendfunc cuCtxSynchronize

pfunc cuMemAlloc
    push rbx
    sub rsp, 8
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .ic
    test rdi, rdi
    jz .iv
    test rsi, rsi
    jz .iv
    mov rbx, rdi
    mov rdi, [rax]
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .oom
    mov [rbx], rax
    xor eax, eax
    jmp .ret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    jmp .ret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    jmp .ret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuMemAlloc

pfunc cuMemFree
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .ic
    mov rsi, rdi
    mov rdi, [rax]
    call PLT.fermi_free
    test eax, eax
    mov ecx, CUDA_ERROR_INVALID_VALUE
    cmovnz eax, ecx
    pret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    pret
pendfunc cuMemFree

pfunc cuMemcpyHtoD
    xor ecx, ecx
    call PLT.cuMemcpyHtoDAsync
    pret
pendfunc cuMemcpyHtoD

pfunc cuMemcpyDtoH
    xor ecx, ecx
    call PLT.cuMemcpyDtoHAsync
    pret
pendfunc cuMemcpyDtoH

pfunc cuMemcpyDtoD
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .ic
    mov rcx, rdx                ; n
    mov rdx, rdi                ; dst
    mov rdi, [rax]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    mov ecx, CUDA_ERROR_INVALID_VALUE
    cmovnz eax, ecx
    pret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    pret
pendfunc cuMemcpyDtoD

pfunc cuModuleLoadDataEx
    push rbx
    sub rsp, 8
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .ic
    test rdi, rdi
    jz .ii
    test rsi, rsi
    jz .ii
    test rdx, rdx
    jz .ii
    test dl, 7
    jnz .ii
    mov rbx, rdi
    mov rdi, [rax]
    lea rcx, [rsp]
    call PLT.fermi_load_code
    test eax, eax
    jnz .oom
    mov edi, 1
    mov esi, 8
    call PLT.calloc
    test rax, rax
    jz .oom
    mov ecx, [rsp]
    mov [rax], ecx
    mov dword [rax + 4], 63
    mov [rbx], rax
    xor eax, eax
    jmp .ret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    jmp .ret
.ii: mov eax, CUDA_ERROR_INVALID_IMAGE
    jmp .ret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuModuleLoadDataEx

pfunc cuModuleLoadData
    push rbx
    push r12
    test rsi, rsi
    jz .ii
    cmp dword [rsi], 0x444F4D46
    jne .ii
    mov edx, [rsi + 4]
    test edx, edx
    jz .ii
    mov rbx, rdi
    mov r12, rsi
    add rsi, 16
    call cuModuleLoadDataEx
    test eax, eax
    jnz .ret
    mov ecx, [r12 + 8]
    test ecx, ecx
    jz .ret
    cmp ecx, 63
    ja .ret
    mov rdx, [rbx]
    mov [rdx + 4], ecx
    jmp .ret
.ii: mov eax, CUDA_ERROR_INVALID_IMAGE

include 'libcuda_fermi_p2_s2.inc'
include 'libcuda_fermi_p2_s3.inc'

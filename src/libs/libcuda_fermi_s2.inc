.op:
    mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .nd
    mov rbx, rax
    mov rdi, rbx
    mov esi, 2
    call PLT.fermi_boost
    mov edi, 1
    mov esi, 16
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [rax], rbx
    mov [g_fcu_cur_ctx], rax
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov rdi, rbx
    call PLT.fermi_close
    mov eax, CUDA_ERROR_OUT_OF_MEMORY
    jmp .ret
.ni: mov eax, CUDA_ERROR_NOT_INITIALIZED
    jmp .ret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    jmp .ret
.nd: mov eax, CUDA_ERROR_NO_DEVICE
.ret:
    pop r12
    pop rbx
    pret
pendfunc cuCtxCreate

include 'libcuda_fermi_p2.inc'
pic_noexec_stack

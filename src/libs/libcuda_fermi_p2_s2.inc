.ret:
    pop r12
    pop rbx
    pret
pendfunc cuModuleLoadData

pfunc cuModuleUnload
    call PLT.free
    xor eax, eax
    pret
pendfunc cuModuleUnload

pfunc cuEventDestroy
    call PLT.free
    xor eax, eax
    pret
pendfunc cuEventDestroy

pfunc cuEventSynchronize
    call cuCtxSynchronize
    pret
pendfunc cuEventSynchronize

pfunc cuModuleGetFunction
    push rbx
    push r12
    test rdi, rdi
    jz .iv
    test rsi, rsi
    jz .iv
    mov rbx, rdi
    mov r12, rsi
    mov edi, 1
    mov esi, 8
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rcx, [r12]
    mov [rax], rcx
    mov [rbx], rax
    xor eax, eax
    pop r12
    pop rbx
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pop r12
    pop rbx
    pret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
    pop r12
    pop rbx
    pret
pendfunc cuModuleGetFunction

; cuLaunchKernel(f, gx, gy, gz, bx, by, [rbp+16]=bz, [24]=shared, [32]=hStream, [40]=params, [48]=extra)
pfunc cuLaunchKernel
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 104                ; [rsp+0..56]=8 args, [rsp+64]=gpu_ns, [rsp+72..96]=saved gx..by
    mov rbx, [g_fcu_cur_ctx]
    test rbx, rbx
    jz .iv
    test rdi, rdi
    jz .iv
    mov r13d, [rdi]             ; code_off
    mov r12d, [rdi + 4]         ; gpr
    mov [rsp + 72], esi         ; gx
    mov [rsp + 76], edx         ; gy
    mov [rsp + 80], ecx         ; gz
    mov [rsp + 84], r8d         ; bx
    mov [rsp + 88], r9d         ; by
    xor r14d, r14d              ; cb = NULL
    xor r15d, r15d              ; cb_sz = 0
    mov rax, [rbp + 48]         ; extra
    test rax, rax
    jz .try_kp
.ex_loop:
    mov rcx, [rax]
    test rcx, rcx
    jz .do_launch
    cmp rcx, 1
    jne .ex2
    mov r14, [rax + 8]
    jmp .ex_next
.ex2:
    cmp rcx, 2
    jne .ex3
    mov rcx, [rax + 8]
    mov r15, [rcx]
    jmp .ex_next
.ex3:
    cmp rcx, 0xF0
    jne .ex_next
    mov rcx, [rax + 8]
    mov r12d, [rcx]
.ex_next:
    add rax, 16
    jmp .ex_loop
.try_kp:
    mov rax, [rbp + 40]         ; kernelParams
    test rax, rax
    jz .do_launch
    mov r14, [rax]
    mov r15d, 64
.do_launch:
    mov qword [rsp + 64], 0     ; gpu_ns = 0
    mov eax, [rsp + 88]
    mov [rsp], rax              ; by
    mov eax, [rbp + 16]
    mov [rsp + 8], rax          ; bz
    mov [rsp + 16], r12         ; gpr
    mov eax, [rbp + 24]
    mov [rsp + 24], rax         ; shared
    mov [rsp + 32], r14         ; cb
    mov [rsp + 40], r15         ; cb_sz
    xor eax, eax
    cmp qword [rbp + 32], 0     ; hStream != NULL
    setne al
    mov [rsp + 48], rax         ; async_flag
    lea rax, [rsp + 64]
    mov [rsp + 56], rax         ; &gpu_ns
    mov rdi, [rbx]
    mov esi, r13d               ; code_off
    mov edx, [rsp + 72]         ; gx
    mov ecx, [rsp + 76]         ; gy
    mov r8d, [rsp + 80]         ; gz
    mov r9d, [rsp + 84]         ; bx
    call PLT.fermi_launch
    test eax, eax
    jnz .fail
    mov rax, [rsp + 64]
    mov [rbx + 8], rax          ; last_gpu_ns
    xor eax, eax
    jmp .ret
.fail:
    mov eax, CUDA_ERROR_LAUNCH_FAILED
    jmp .ret
.iv:
    mov eax, CUDA_ERROR_INVALID_VALUE
.ret:
    add rsp, 104
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cuLaunchKernel

pfunc cuEventCreate
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .iv
    mov rbx, rdi
    mov edi, 1
    mov esi, 24
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [rbx], rax
    xor eax, eax
    jmp .ret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    jmp .ret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuEventCreate


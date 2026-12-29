pfunc cuEventRecord
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .iv
    mov rbx, rdi
    call cu_mono_ns
    mov [rbx], rax
    mov rcx, [g_fcu_cur_ctx]
    test rcx, rcx
    jz .ok
    mov rax, [rcx + 8]
    test rax, rax
    jz .ok
    mov dword [rbx + 8], 1
    mov [rbx + 16], rax
.ok:
    xor eax, eax
    jmp .ret
.iv:
    mov eax, CUDA_ERROR_INVALID_VALUE
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc cuEventRecord

pfunc cuEventElapsedTime
    test rdi, rdi
    jz .iv
    test rsi, rsi
    jz .iv
    test rdx, rdx
    jz .iv
    cmp dword [rdx + 8], 0
    jz .host_ts
    mov rax, [rdx + 16]
    jmp .conv
.host_ts:
    mov rax, [rdx]
    sub rax, [rsi]
.conv:
    cvtsi2sd xmm0, rax
    mulsd xmm0, [k_inv_1e6]
    cvtsd2ss xmm0, xmm0
    movss [rdi], xmm0
    xor eax, eax
    pret
.iv:
    mov eax, CUDA_ERROR_INVALID_VALUE
    pret
pendfunc cuEventElapsedTime

pfunc fermi_push_raw
    push rbx
    sub rsp, 88
    test edx, edx
    jz .ei
    cmp edx, 3800
    ja .ei
    mov rbx, rcx
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], edx
    mov r8d, edx
    shl r8, 2
    mov rcx, rsi
    mov esi, FIPC_OP_PUSH_RAW
    mov rdx, rsp
    lea r9, [rsp + 48]
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .r
    mov rcx, [rsp + 48 + REP_Q0]
    mov [rbx], rcx
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 88
    pop rbx
    pret
pendfunc fermi_push_raw

pfunc fermi_push_raw_async
    sub rsp, 48
    test edx, edx
    jz .ei
    cmp edx, 3800
    ja .ei
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], edx
    mov r8d, edx
    shl r8, 2
    mov rcx, rsi
    mov esi, FIPC_OP_PUSH_RAW_ASYNC
    mov rdx, rsp
    call fermi_rpc_noreply
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 48
    pret
pendfunc fermi_push_raw_async

.op:
    mov r13, rax
    mov rdi, r13
    xor esi, esi
    mov edx, 2
    call PLT.fseek
    mov rdi, r13
    call PLT.ftell
    mov r14, rax
    mov rdi, r13
    xor esi, esi
    xor edx, edx
    call PLT.fseek
    test r14, r14
    jle .cl_ei
    cmp r14, 0x40000
    jg .cl_ei
    mov rdi, r14
    call PLT.malloc
    test rax, rax
    jz .cl_om
    mov r15, rax
    mov rdi, r15
    mov esi, 1
    mov rdx, r14
    mov rcx, r13
    call PLT.fread
    mov [rsp], rax
    mov rdi, r13
    call PLT.fclose
    mov rax, [rsp]
    cmp rax, r14
    jne .eio
    mov rdi, rbx
    mov rsi, r15
    mov rdx, r14
    mov rcx, r12
    call fermi_load_code
    mov ebx, eax
    jmp .fr
.eio: mov ebx, -EIO
.fr: mov rdi, r15
    call PLT.free
    mov eax, ebx
    jmp .ret
.cl_ei:
    mov rdi, r13
    call PLT.fclose
    mov eax, -EINVAL
    jmp .ret
.cl_om:
    mov rdi, r13
    call PLT.fclose
    mov eax, -ENOMEM
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_load_kernel_file

; fermi_launch(ctx, off, gx, gy, gz, bx, [rbp+16]=by,[24]=bz,[32]=gpr,[40]=sh,[48]=cb0,[56]=cb_sz,[64]=async,[72]=gpu_ns*)
pfunc fermi_launch
    push rbx
    sub rsp, 88                 ; [rsp]=a[10](40B), [rsp+48]=rep(32B)
    mov r10, [rbp + 56]         ; cb0_bytes
    test r10b, 3
    jnz .ei
    cmp r10, 256
    ja .ei
    mov [rsp], esi              ; code_off
    mov [rsp + 4], edx          ; gx
    mov [rsp + 8], ecx          ; gy
    mov [rsp + 12], r8d         ; gz
    mov [rsp + 16], r9d         ; bx
    mov eax, [rbp + 16]
    mov [rsp + 20], eax         ; by
    mov eax, [rbp + 24]
    mov [rsp + 24], eax         ; bz
    mov eax, [rbp + 32]
    mov [rsp + 28], eax         ; gpr
    mov eax, [rbp + 40]
    mov [rsp + 32], eax         ; shared
    mov eax, r10d
    shr eax, 2
    mov [rsp + 36], eax         ; cb_words
    mov rcx, [rbp + 48]         ; cb0
    mov r8, r10                 ; cb0_bytes
    mov rbx, [rbp + 72]         ; gpu_ns*
    cmp dword [rbp + 64], 0     ; async_flag
    je .sync_l
    test rbx, rbx
    jnz .async_rep
    mov esi, FIPC_OP_LAUNCH_ASYNC
    mov rdx, rsp
    call fermi_rpc_noreply
    jmp .r
.async_rep:
    mov esi, FIPC_OP_LAUNCH_ASYNC
    jmp .do_rpc
.sync_l:
    mov esi, FIPC_OP_LAUNCH
.do_rpc:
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
pendfunc fermi_launch

pfunc fermi_sync
    push rbx
    push r12
    sub rsp, 48                 ; [rsp]=rep(32B)
    test rdi, rdi
    jz .ei
    cmp dword [rdi + OFF_FC_ASYNC], 0
    jne .do
    cmp qword [rdi + OFF_FC_TXLEN], 0
    jne .do
    test rsi, rsi
    jnz .do
    test rdx, rdx
    jnz .do
    xor eax, eax
    jmp .r
.do:
    mov rbx, rsi
    mov r12, rdx
    mov esi, FIPC_OP_SYNC
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .bo
    mov rcx, [rsp + REP_Q0]
    mov [rbx], rcx
.bo: test r12, r12
    jz .r
    mov ecx, [rsp + REP_AUX]
    mov [r12], ecx
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 48
    pop r12
    pop rbx
    pret
pendfunc fermi_sync


.take_fd:
    mov r15d, eax
.cnext:
    add r9, 7
    and r9, -8
    add rdx, r9
    jmp .cloop
.rcv_done:
    mov eax, [rsp + 64 + REP_STATUS]
    test eax, eax
    jnz .cl_fd_ret
    test r15d, r15d
    js .eproto
    xor edi, edi
    mov rsi, [rsp + 64 + REP_Q1]
    mov edx, 3                  ; PROT_READ|PROT_WRITE
    mov ecx, 1                  ; MAP_SHARED
    mov r8d, r15d
    xor r9d, r9d
    call PLT.mmap
    cmp rax, -1
    jne .map_ok
    call PLT.__errno_location
    mov r14d, [rax]
    neg r14d
    mov edi, r15d
    call PLT.close
    mov rdi, rsp
    xor eax, eax
    mov ecx, 5
    rep stosq
    mov rax, [rsp + 64 + REP_Q0]
    mov [rsp], eax
    shr rax, 32
    mov [rsp + 4], eax
    mov rdi, rbx
    mov esi, FIPC_OP_GTT_FREE
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_rpc
    mov eax, r14d
    jmp .ret
.map_ok:
    mov rcx, [rsp + 64 + REP_Q0]
    mov [r13 + GTT_VA], rcx
    mov rcx, [rsp + 64 + REP_Q1]
    mov [r13 + GTT_SIZE], rcx
    mov ecx, [rsp + 64 + REP_AUX]
    mov [r13 + GTT_HANDLE], ecx
    mov [r13 + GTT_FD], r15d
    mov [r13 + GTT_CPU], rax
    xor eax, eax
    jmp .ret
.ereset:
    mov eax, -ECONNRESET
    jmp .cl_fd_ret
.eproto:
    mov eax, -EPROTO
    jmp .ret
.cl_fd_ret:
    test r15d, r15d
    js .ret
    mov [rsp + 216], rax
    mov edi, r15d
    call PLT.close
    mov rax, [rsp + 216]
    jmp .ret
.enodev_r0:
    mov eax, -ENODEV
    jmp .ret
.ei: mov eax, -EINVAL
.ret:
    add rsp, 232
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_gtt_alloc

pfunc fermi_gtt_free
    push rbx
    push r12
    push r13
    sub rsp, 56
    test rsi, rsi
    jz .z
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; buf
    xor r13d, r13d              ; rc = 0
    mov rdi, [r12 + GTT_CPU]
    test rdi, rdi
    jz .cl
    mov rsi, [r12 + GTT_SIZE]
    test rsi, rsi
    jz .cl
    call PLT.munmap
.cl:
    mov edi, [r12 + GTT_FD]
    test edi, edi
    js .rpc
    call PLT.close
.rpc:
    test rbx, rbx
    jz .clr
    cmp dword [rbx + OFF_FC_R0], 0
    jne .clr
    mov rax, [r12 + GTT_VA]
    cmp rax, FERMI_VA_GTT_BASE
    jb .clr
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], eax
    shr rax, 32
    mov [rsp + 4], eax
    mov rdi, rbx
    mov esi, FIPC_OP_GTT_FREE
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_rpc
    mov r13d, eax
.clr:
    mov qword [r12], 0
    mov qword [r12 + 8], 0
    mov qword [r12 + 16], 0
    mov qword [r12 + 24], 0
    mov dword [r12 + GTT_FD], -1
    mov eax, r13d
    jmp .ret
.z: xor eax, eax
.ret:
    add rsp, 56
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_gtt_free

pic_noexec_stack

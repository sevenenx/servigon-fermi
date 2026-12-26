kfunc fermi_dmabuf_ioctl_export
    push rbx
    push r12
    push r13
    sub rsp, 88                 ; [rsp]=req(16B), [rsp+16]=exp(SZ_DMABUF_EXP_INFO=56B)
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov edx, SZ_UAPI_EXPORT
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rbx
    mov esi, [rsp + UEXP_HANDLE]
    call PLT.fermi_get_buf
    test rax, rax
    jz .enoent
    mov r13, rax                ; buf
    lea rdi, [rsp + 16]
    xor eax, eax
    mov ecx, SZ_DMABUF_EXP_INFO / 8
    rep stosq
    lea rax, [str_exp_name]
    mov [rsp + 16 + OFF_EXP_NAME], rax
    lea rax, [__this_module]
    mov [rsp + 16 + OFF_EXP_OWNER], rax
    lea rax, [fermi_db_ops]
    mov [rsp + 16 + OFF_EXP_OPS], rax
    mov rax, [r13 + DBUF_SIZE]
    mov [rsp + 16 + OFF_EXP_SIZE], rax
    mov dword [rsp + 16 + OFF_EXP_FLAGS], K_O_CLOEXEC or K_O_RDWR
    mov [rsp + 16 + OFF_EXP_PRIV], r13
    lea rdi, [rsp + 16]
    call PLT.dma_buf_export
    cmp rax, -4096
    ja .err_exp
    mov rbx, rax                ; dmabuf
    mov rdi, rbx
    mov esi, K_O_CLOEXEC or K_O_RDWR
    call PLT.dma_buf_fd
    test eax, eax
    js .err_fd
    mov [rsp + UEXP_FD], eax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_EXPORT
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    xor eax, eax
    jmp .ret
.err_fd:
    movsxd r12, eax
    mov rdi, rbx
    call PLT.dma_buf_put
    mov rax, r12
    jmp .ret
.err_exp:
    mov r12, rax
    mov rdi, r13
    call PLT.fermi_buf_put
    mov rax, r12
    jmp .ret
.enoent:
    mov rax, -ENOENT
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 88
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dmabuf_ioctl_export

kmod_noexec_stack

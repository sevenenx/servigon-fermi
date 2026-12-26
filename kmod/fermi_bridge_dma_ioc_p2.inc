kfunc fermi_dma_ioctl_pages
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 32                 ; [rsp]=req(24B) + align
    mov rbx, rdi
    mov rdi, rsp
    mov edx, SZ_UAPI_PAGES
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    cmp qword [rsp + UPAGES_USER_PTR], 0
    je .einval
    mov rdi, rbx
    mov esi, [rsp + UPAGES_HANDLE]
    call PLT.fermi_get_buf
    test rax, rax
    jz .enoent
    mov r12, rax                ; buf
    mov eax, [rsp + UPAGES_START]
    mov ecx, [r12 + DBUF_NPAGES]
    cmp eax, ecx
    ja .bad_range
    sub ecx, eax
    cmp [rsp + UPAGES_COUNT], ecx
    ja .bad_range
    mov r13, [r12 + DBUF_DMAS]
    lea rsi, [r13 + rax*8]      ; &buf->dma_addrs[start_page]
    mov edx, [rsp + UPAGES_COUNT]
    shl rdx, 3                  ; count * 8 bytes
    mov rdi, [rsp + UPAGES_USER_PTR]
    call PLT._copy_to_user
    mov r14, rax
    mov rdi, r12
    call PLT.fermi_buf_put
    xor eax, eax
    mov rcx, -EFAULT
    test r14, r14
    cmovnz rax, rcx
    jmp .ret
.bad_range:
    mov rdi, r12
    call PLT.fermi_buf_put
.einval:
    mov rax, -EINVAL
    jmp .ret
.enoent:
    mov rax, -ENOENT
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 32
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dma_ioctl_pages

; long fermi_dma_ioctl_free(struct fermi_file_ctx *ctx, unsigned long arg)
kfunc fermi_dma_ioctl_free
    push rbx
    push r12
    sub rsp, 16
    mov rbx, rdi
    mov rdi, rsp
    mov edx, SZ_UAPI_FREE
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov r12d, [rsp + UFREE_HANDLE]
    test r12d, r12d
    jz .einval
    cmp r12d, FERMI_BRIDGE_MAX_BUFS
    ja .einval
    dec r12d
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_lock
    mov rdi, [rbx + FCTX_BUFS + r12*8]
    mov qword [rbx + FCTX_BUFS + r12*8], 0
    mov r12, rdi
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    test r12, r12
    jz .enoent
    mov rdi, r12
    call PLT.fermi_buf_put
    xor eax, eax
    jmp .ret
.enoent:
    mov rax, -ENOENT
    jmp .ret
.einval:
    mov rax, -EINVAL
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 16
    pop r12
    pop rbx
    kret
kendfunc fermi_dma_ioctl_free

kmod_noexec_stack

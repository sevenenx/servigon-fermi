; =============================================================================
; fermi_bridge_pfifo_p4.inc - Ring-0 Submit IOCTL Wrapper (v6.1)
; =============================================================================

; long fermi_ioctl_submit(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_submit
    push rbx
    push r12
    sub rsp, 64
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_SUBMIT
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_submit_exec
    mov ebx, eax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_SUBMIT
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    movsxd rax, ebx
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 64
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_submit

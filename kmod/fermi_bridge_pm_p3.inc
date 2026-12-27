; =============================================================================
; fermi_bridge_pm_p3.inc - Ring-0 PowerMizer Exec & IOCTL Entry (v6.0)
; =============================================================================

; int fermi_pm_exec(rdi=kreq, rdx=fdev) - kreq is already kernel memory!
kfunc fermi_pm_exec
    push rbx
    push r12
    mov r12, rdi
    mov rbx, rdx
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR0], 0
    je .enodev
    mov eax, [r12 + UPM_CMD]
    cmp eax, 3
    ja .einval
    test eax, eax
    jz .fill
    cmp eax, 1
    jne .not_turbo
    mov rdi, rbx
    call fermi_pm_boost_turbo
    jmp .fill
.not_turbo:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [r12 + UPM_CMD], 2
    jne .deep
    call pm_set_balanced_nl
    jmp .unlk
.deep:
    call pm_set_deep_idle_nl
.unlk:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
.fill:
    mov eax, [rbx + FDEV_PM_MHZ]
    test eax, eax
    jnz .mhz_ok
    mov eax, 540
.mhz_ok:
    mov [r12 + UPM_MHZ], eax
    mov rdi, rbx
    call fermi_pm_read_therm
    mov [r12 + UPM_THERM], eax
    mov eax, [rbx + FDEV_PM_MODE]
    mov [r12 + UPM_MODE], eax
    mov eax, [rbx + FDEV_THROTTLE_CNT]
    mov [r12 + UPM_THROTTLE], eax
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_pm_exec

; long fermi_ioctl_pm(struct fermi_dev *fdev, void __user *arg)
kfunc fermi_ioctl_pm
    push rbx
    push r12
    sub rsp, 32
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_PM_CTL
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_pm_exec
    test eax, eax
    js .ret_err
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_PM_CTL
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    xor eax, eax
    jmp .ret
.ret_err:
    movsxd rax, eax
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 32
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_pm
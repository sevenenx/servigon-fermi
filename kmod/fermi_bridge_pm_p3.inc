; =============================================================================
; fermi_bridge_pm_p3.inc - Ring-0 PowerMizer Exec, Scanout Clk & IOCTL (v6.0.3)
; =============================================================================

; void fermi_pm_ensure_scanout_clk(struct fermi_dev *fdev)
; Raises XBAR divider back to <= 2 (270 MHz) before DP scanout wakes from 45 MHz idle.
; Strict lock order: PFIFO_LOCK(1) -> PM_LOCK(2) (called before DISP_LOCK(3)!).
kfunc fermi_pm_ensure_scanout_clk
    push rbx
    push r12
    mov rbx, rdi
    test rbx, rbx
    jz .done
    mov r12, [rbx + FDEV_BAR0]
    test r12, r12
    jz .done
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0 ; prevent XBAR re-drop before EVO sets SOR_PWR=1
    mov eax, [r12 + NV_CLK_OUT_DIV_XBR]
    and eax, 0x3F
    cmp eax, 2
    jbe .unlk
    pm_rmw32 r12, NV_CLK_OUT_DIV_XBR, 0x3F, 2
.unlk:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_pm_ensure_scanout_clk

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
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    cmp dword [r12 + UPM_CMD], 1
    jne .not_turbo
    mov rdi, rbx
    call fermi_pm_boost_turbo_locked
    jmp .unlk_pf
.not_turbo:
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [r12 + UPM_CMD], 2
    jne .deep
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    call pm_set_balanced_nl
    jmp .unlk_pm
.deep:
    call pm_set_deep_idle_nl
.unlk_pm:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
.unlk_pf:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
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

include 'fermi_bridge_pm_idle.inc'

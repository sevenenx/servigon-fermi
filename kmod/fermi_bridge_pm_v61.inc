; =============================================================================
; fermi_bridge_pm_v61.inc - v6.1 Per-FD Boost Release, Display Clk & Runtime-PM
; Strict ascending lock order: PFIFO_LOCK(1) -> drain -> PM_LOCK(2)
; =============================================================================

; void fermi_pm_release_ctx(struct fermi_file_ctx *ctx)
; Called from fermi_release / fermi_drm_postclose (incl. SIGKILL!): drops clocks
; immediately to deep-idle when the last boosted client exits.
kfunc fermi_pm_release_ctx
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    cmp dword [rdi + FCTX_BOOSTED], 0
    je .done
    mov dword [rdi + FCTX_BOOSTED], 0
    mov rbx, [rdi + FCTX_FDEV]
    test rbx, rbx
    jz .done
    mov eax, -1
    lock xadd [rbx + FDEV_BOOST_REFS], eax
    cmp eax, 1
    jne .done                   ; another boosted FD still alive
    cmp qword [rbx + FDEV_BAR0], 0
    je .done
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_BOOST_REFS], 0
    jne .unlk_both
    call pm_set_deep_idle_nl
.unlk_both:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.done:
    add rsp, 8
    pop rbx
    kret
kendfunc fermi_pm_release_ctx

; void fermi_pm_ensure_balanced_locked(struct fermi_dev *fdev)
; Caller holds FDEV_PFIFO_LOCK! Lifts deep-idle (17 MHz) -> balanced (540 MHz)
; for fast Ring-0 0x9039 display FB DMA without jumping to hot 1575 MHz turbo.
kfunc fermi_pm_ensure_balanced_locked
    push rbx
    sub rsp, 8
    mov rbx, rdi
    test rbx, rbx
    jz .done
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    cmp dword [rbx + FDEV_PM_MODE], 2
    jne .done
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_PM_MODE], 2
    jne .unlk
    call pm_set_balanced_nl
.unlk:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
.done:
    add rsp, 8
    pop rbx
    kret
kendfunc fermi_pm_ensure_balanced_locked

; int fermi_pm_runtime_suspend(struct device *dev)
; Safe PCIe Runtime-PM: refuses suspend (-EBUSY) if ANY client is open OR ANY
; DisplayPort SOR is active (preserving Gate D8 dual-DP monitors!), otherwise
; parks GPC/XBAR at deepest idle (17 / 45 MHz) under PFIFO_LOCK -> PM_LOCK.
kfunc fermi_pm_runtime_suspend
    push rbx
    sub rsp, 8
    mov rbx, [rdi + OFF_DEV_DRVDATA]
    test rbx, rbx
    jz .ok
    cmp dword [rbx + FDEV_CLIENTS], 0
    jne .ebusy
    mov rcx, [rbx + FDEV_BAR0]
    test rcx, rcx
    jz .ok
    mov eax, [rcx + NV_SOR1_PWR]
    or eax, [rcx + NV_SOR2_PWR]
    or eax, [rcx + NV_SOR3_PWR]
    test eax, 1
    jnz .ebusy                  ; external DP monitor active -> keep D0!
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_CLIENTS], 0
    jne .unlk_ebusy
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    call pm_set_deep_idle_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.ok:
    xor eax, eax
    jmp .ret
.unlk_ebusy:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.ebusy:
    mov eax, -EBUSY
.ret:
    add rsp, 8
    pop rbx
    kret
kendfunc fermi_pm_runtime_suspend

; int fermi_pm_runtime_resume(struct device *dev)
kfunc fermi_pm_runtime_resume
    mov rdi, [rdi + OFF_DEV_DRVDATA]
    test rdi, rdi
    jz .ok
    call fermi_pm_ensure_scanout_clk
.ok:
    xor eax, eax
    kret
kendfunc fermi_pm_runtime_resume

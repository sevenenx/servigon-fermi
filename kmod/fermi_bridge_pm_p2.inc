; =============================================================================
; fermi_bridge_pm_p2.inc - Quiesced Balanced/Idle/Turbo Transitions (v6.0.3)
; Every PLL/SSEL/DIV/VID write requires PFIFO_LOCK(1) + quiesce + PM_LOCK(2)!
; =============================================================================

; static void pm_set_balanced_nl(rbx=fdev) - caller holds PFIFO_LOCK & PM_LOCK
klfunc pm_set_balanced_nl
    push r12
    sub rsp, 8
    mov r12, [rbx + FDEV_BAR0]
    pm_clr32 r12, NV_CLK_SSEL, 5
    pm_clr32 r12, NV_CLK_GPCPLL_CFG, 0x15
    pm_clr32 r12, NV_CLK_XBARPLL_CFG, 0x15
    mov r8, r12
    mov esi, GF108_VID_BAL
    call pm_set_vid
    pm_clr32 r12, NV_CLK_OUT_DIV0, 0x3F
    pm_clr32 r12, NV_CLK_OUT_DIV_XBR, 0x3F
    mov dword [rbx + FDEV_PM_MODE], 0
    mov dword [rbx + FDEV_PM_MHZ], 540
    add rsp, 8
    pop r12
    kret
kendfunc pm_set_balanced_nl

; static void pm_set_deep_idle_nl(rbx=fdev) - clocks down FIRST, then Vcore!
klfunc pm_set_deep_idle_nl
    push r12
    sub rsp, 8
    mov r12, [rbx + FDEV_BAR0]
    pm_clr32 r12, NV_CLK_SSEL, 5
    pm_clr32 r12, NV_CLK_GPCPLL_CFG, 0x15
    pm_clr32 r12, NV_CLK_XBARPLL_CFG, 0x15
    pm_rmw32 r12, NV_CLK_OUT_DIV0, 0x3F, 62
    mov ecx, 22
    mov eax, [r12 + NV_SOR1_PWR]
    or eax, [r12 + NV_SOR2_PWR]
    or eax, [r12 + NV_SOR3_PWR]
    test eax, 1
    jz .xbr
    mov ecx, 2
.xbr:
    pm_rmw32 r12, NV_CLK_OUT_DIV_XBR, 0x3F, ecx
    mov r8, r12
    mov esi, GF108_VID_IDLE
    call pm_set_vid
    mov dword [rbx + FDEV_PM_MODE], 2
    mov dword [rbx + FDEV_PM_MHZ], 17
    add rsp, 8
    pop r12
    kret
kendfunc pm_set_deep_idle_nl

; static int pm_set_turbo_nl(rbx=fdev) - caller holds PFIFO_LOCK & PM_LOCK
klfunc pm_set_turbo_nl
    push r12
    sub rsp, 8
    mov r12, [rbx + FDEV_BAR0]
    mov r8, r12
    mov esi, GF108_VID_TURBO
    call pm_set_vid
    test eax, eax
    js .ret
    pm_clr32 r12, NV_CLK_OUT_DIV0, 0x3F
    pm_clr32 r12, NV_CLK_OUT_DIV_XBR, 0x3F
    mov r8, r12
    mov esi, 2
    mov edx, GF108_COEF_XBAR950
    call pm_prog_pll
    test eax, eax
    js .rollback
    mov r8, r12
    xor esi, esi
    mov edx, GF108_COEF_GPC1575
    call pm_prog_pll
    test eax, eax
    js .rollback
    mov dword [rbx + FDEV_PM_MODE], 1
    mov dword [rbx + FDEV_PM_MHZ], 1575
    xor eax, eax
    jmp .ret
.rollback:
    call pm_set_balanced_nl
    mov eax, -ETIMEDOUT
.ret:
    add rsp, 8
    pop r12
    kret
kendfunc pm_set_turbo_nl

; int fermi_pm_boost_turbo_locked(struct fermi_dev *fdev)
; Caller MUST hold FDEV_PFIFO_LOCK! 0 ns hotpath + 75/68C hysteresis + quiesce!
kfunc fermi_pm_boost_turbo_locked
    push rbx
    push r12
    mov rbx, rdi
    test rbx, rbx
    jz .enodev
    mov r12, [rbx + FDEV_BAR0]
    test r12, r12
    jz .enodev
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    mov eax, [rbx + FDEV_PM_MODE]
    cmp eax, 1
    je .fast_chk
    test eax, eax
    jnz .slow
    cmp dword [rbx + FDEV_PM_THROTTLED], 0
    je .slow
.fast_chk:
    test byte [rbx + FDEV_LAUNCHES], 63 ; poll silicon therm every 64 submits (~0.2 ms)
    jz .slow
    xor eax, eax
    jmp .ret
.slow:
    mov eax, [r12 + NV_PTHERM_TEMP]
    and eax, 0x1FF
    mov ecx, [rbx + FDEV_THERM_CAP]
    test ecx, ecx
    jnz .cap_ok
    mov ecx, GF108_THERM_LIMIT
.cap_ok:
    cmp eax, ecx
    jb .below_lim
    mov dword [rbx + FDEV_PM_THROTTLED], 1
    jmp .want_bal
.below_lim:
    cmp dword [rbx + FDEV_PM_THROTTLED], 0
    je .want_turbo
    sub ecx, (GF108_THERM_LIMIT - GF108_THERM_RESUME) ; 7 C hysteresis floor (default 68 C)!
    cmp eax, ecx
    ja .want_bal
    mov dword [rbx + FDEV_PM_THROTTLED], 0
.want_turbo:
    cmp dword [rbx + FDEV_PM_MODE], 1
    je .ret_ok
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    call pm_set_turbo_nl
    mov r12d, eax
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
    mov eax, r12d
    jmp .ret
.want_bal:
    cmp dword [rbx + FDEV_PM_MODE], 0
    je .ret_ok
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .bal_go
    inc dword [rbx + FDEV_THROTTLE_CNT]
.bal_go:
    call pm_drain_pfifo_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    call pm_set_balanced_nl
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
.ret_ok:
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_pm_boost_turbo_locked

; int fermi_pm_boost_turbo(struct fermi_dev *fdev) - standalone PFIFO-locked wrapper
kfunc fermi_pm_boost_turbo
    push rbx
    push r12
    mov rbx, rdi
    test rbx, rbx
    jz .enodev
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov rdi, rbx
    call fermi_pm_boost_turbo_locked
    mov r12d, eax
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, r12d
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_pm_boost_turbo

include 'fermi_bridge_pm_p3.inc'

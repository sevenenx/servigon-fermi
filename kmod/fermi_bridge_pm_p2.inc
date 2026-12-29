; =============================================================================
; fermi_bridge_pm_p2.inc - PowerMizer Balanced/Idle/Turbo Transitions (v6.0)
; =============================================================================

; static void pm_set_balanced_nl(rbx=fdev) - caller holds FDEV_PM_LOCK
klfunc pm_set_balanced_nl
    push r12
    mov r12, [rbx + FDEV_BAR0]
    mov r8, r12
    mov esi, NV_CLK_SSEL
    mov edx, 5
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_GPCPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_XBARPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, GF108_VID_BAL
    call pm_set_vid
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV0
    mov edx, 0x3F
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    xor ecx, ecx
    call pm_mask32
    mov dword [rbx + FDEV_PM_MODE], 0
    mov dword [rbx + FDEV_PM_MHZ], 540
    pop r12
    kret
kendfunc pm_set_balanced_nl

; static void pm_set_deep_idle_nl(rbx=fdev) - clocks down FIRST, then Vcore!
klfunc pm_set_deep_idle_nl
    push r12
    mov r12, [rbx + FDEV_BAR0]
    mov r8, r12
    mov esi, NV_CLK_SSEL
    mov edx, 5
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_GPCPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_XBARPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV0
    mov edx, 0x3F
    mov ecx, 62
    call pm_mask32
    mov ecx, 22
    mov eax, [r12 + NV_SOR1_PWR]
    or eax, [r12 + NV_SOR2_PWR]
    or eax, [r12 + NV_SOR3_PWR]
    test eax, 1
    jz .xbr
    mov ecx, 2
.xbr:
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    call pm_mask32
    mov r8, r12
    mov esi, GF108_VID_IDLE
    call pm_set_vid
    mov dword [rbx + FDEV_PM_MODE], 2
    mov dword [rbx + FDEV_PM_MHZ], 17
    pop r12
    kret
kendfunc pm_set_deep_idle_nl

; int fermi_pm_boost_turbo(struct fermi_dev *fdev)
kfunc fermi_pm_boost_turbo
    push rbx
    push r12
    mov rbx, rdi
    test rbx, rbx
    jz .enodev
    mov r12, [rbx + FDEV_BAR0]
    test r12, r12
    jz .enodev
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .slow
    test byte [rbx + FDEV_LAUNCHES], 63 ; poll silicon therm every 64 submits (~0.2 ms)
    jz .slow
    xor eax, eax
    jmp .ret
.slow:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    mov eax, [r12 + NV_PTHERM_TEMP]
    and eax, 0x1FF
    cmp eax, GF108_THERM_LIMIT
    jb .do_turbo
    inc dword [rbx + FDEV_THROTTLE_CNT]
    cmp dword [rbx + FDEV_PM_MODE], 0
    je .unlock_ok
    call pm_set_balanced_nl
    jmp .unlock_ok
.do_turbo:
    cmp dword [rbx + FDEV_PM_MODE], 1
    je .unlock_ok
    mov r8, r12
    mov esi, GF108_VID_TURBO
    call pm_set_vid
    test eax, eax
    js .unlock
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV0
    mov edx, 0x3F
    xor ecx, ecx
    call pm_mask32
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    xor ecx, ecx
    call pm_mask32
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
.unlock_ok:
    xor eax, eax
    jmp .unlock
.rollback:
    call pm_set_balanced_nl
    mov eax, -ETIMEDOUT
.unlock:
    mov r12d, eax
    lea rdi, [rbx + FDEV_PM_LOCK]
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
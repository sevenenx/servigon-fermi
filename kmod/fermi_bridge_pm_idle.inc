; =============================================================================
; fermi_bridge_pm_idle.inc - Ring-0 Quiesced Dynamic PowerMizer Idle (v6.0.3)
; Periodic 1s delayed_work on system_unbound_wq (0 ns added to submit hotpath):
;   * NEVER modifies clocks/PLL/Vcore while GPU is active (.active -> resched!)
;   * Every idle transition takes PFIFO_LOCK(1) -> verifies FENCE==COMP -> PM_LOCK(2)
;   * 2s idle Turbo (1575) -> Balanced (540); 4s idle Balanced -> Deep Idle (17 MHz)
;   * Keeps XBAR=270 MHz while DP monitors ON; drops XBAR=45 MHz when all OFF
; =============================================================================

; static void fermi_pm_idle_poll(struct work_struct *w)
klfunc fermi_pm_idle_poll
    push rbx
    push r12
    push r13
    sub rsp, 8
    lea rbx, [rdi - FDEV_PM_WORK - OFF_DW_WORK] ; fdev
    cmp dword [rbx + FDEV_PM_ACTIVE], 0
    je .done
    mov r12, [rbx + FDEV_BAR0]
    test r12, r12
    jz .resched
    mov r13, [rbx + FDEV_FENCE_SEQ]
    cmp r13, [rbx + FDEV_PM_LAST_SEQ]
    jne .active
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jne .active
    mov eax, [rbx + FDEV_PM_IDLE_SEC]
    cmp eax, 3600
    jae .idle_chk
    inc eax
    mov [rbx + FDEV_PM_IDLE_SEC], eax
.idle_chk:
    mov ecx, [rbx + FDEV_PM_MODE]
    cmp ecx, 1
    je .chk_turbo
    test ecx, ecx
    jz .chk_bal
    cmp eax, GF108_IDLE_DEEP_S
    jb .resched
    mov edx, [r12 + NV_SOR1_PWR]
    or edx, [r12 + NV_SOR2_PWR]
    or edx, [r12 + NV_SOR3_PWR]
    test edx, 1
    jnz .resched                ; monitor ON -> keep XBAR >= 270 MHz (Gate D8)
    mov edx, [r12 + NV_CLK_OUT_DIV_XBR]
    and edx, 0x3F
    cmp edx, 22
    jae .resched
    jmp .do_transition
.chk_turbo:
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    mov ecx, [rbx + FDEV_THERM_CAP]
    test ecx, ecx
    jnz .tc1
    mov ecx, GF108_THERM_LIMIT
.tc1:
    cmp edx, ecx
    jae .do_transition
    cmp eax, GF108_IDLE_BAL_S
    jb .resched
    jmp .do_transition
.chk_bal:
    cmp eax, GF108_IDLE_DEEP_S
    jb .resched
.do_transition:
    ; Strict ascending lock order: PFIFO_LOCK(1) -> verify quiesced -> PM_LOCK(2)
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    cmp r13, [rbx + FDEV_FENCE_SEQ]
    jne .unlk_pf
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jne .unlk_pf
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    mov ecx, [rbx + FDEV_PM_MODE]
    cmp ecx, 1
    je .do_from_turbo
    test ecx, ecx
    jz .do_from_bal
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_DEEP_S
    jb .unlk_both
    mov eax, [r12 + NV_SOR1_PWR]
    or eax, [r12 + NV_SOR2_PWR]
    or eax, [r12 + NV_SOR3_PWR]
    test eax, 1
    jnz .unlk_both
    pm_rmw32 r12, NV_CLK_OUT_DIV_XBR, 0x3F, 22 ; 45 MHz ultra-cool XBAR when all monitors OFF
    jmp .unlk_both
.do_from_turbo:
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    mov ecx, [rbx + FDEV_THERM_CAP]
    test ecx, ecx
    jnz .tc2
    mov ecx, GF108_THERM_LIMIT
.tc2:
    cmp edx, ecx
    jb .turbo_idle_ok
    mov dword [rbx + FDEV_PM_THROTTLED], 1
    inc dword [rbx + FDEV_THROTTLE_CNT]
    call pm_set_balanced_nl
    jmp .unlk_both
.turbo_idle_ok:
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_BAL_S
    jb .unlk_both
    call pm_set_balanced_nl
    jmp .unlk_both
.do_from_bal:
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_DEEP_S
    jb .unlk_both
    call pm_set_deep_idle_nl
.unlk_both:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
.unlk_pf:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    jmp .resched
.active:
    ; Active compute/DMA: NEVER touch PLL/Vcore asynchronously!
    ; Synchronous 75/68C hysteresis runs under PFIFO_LOCK+drain in fermi_pm_boost_turbo_locked.
    mov [rbx + FDEV_PM_LAST_SEQ], r13
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
.resched:
    cmp dword [rbx + FDEV_PM_ACTIVE], 0
    je .done
    mov edi, 1000
    call PLT.__msecs_to_jiffies
    mov rcx, rax
    mov edi, K_WORK_CPU_UNBOUND
    mov rsi, [system_unbound_wq]
    lea rdx, [rbx + FDEV_PM_WORK]
    call PLT.queue_delayed_work_on
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_pm_idle_poll

; void fermi_pm_idle_start(struct fermi_dev *fdev)
kfunc fermi_pm_idle_start
    push rbx
    sub rsp, 8
    mov rbx, rdi
    test rbx, rbx
    jz .done
    mov rax, [rbx + FDEV_FENCE_SEQ]
    mov [rbx + FDEV_PM_LAST_SEQ], rax
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    mov dword [rbx + FDEV_PM_THROTTLED], 0
    mov rax, K_WORK_DATA_INIT_VAL
    mov [rbx + FDEV_PM_WORK + OFF_DW_WORK_DATA], rax
    lea rax, [rbx + FDEV_PM_WORK + OFF_DW_WORK_ENT]
    mov [rax], rax
    mov [rax + 8], rax
    lea rax, [fermi_pm_idle_poll]
    mov [rbx + FDEV_PM_WORK + OFF_DW_WORK_FN], rax
    lea rdi, [rbx + FDEV_PM_WORK + OFF_DW_TIMER]
    lea rsi, [delayed_work_timer_fn]
    mov edx, K_TIMER_IRQSAFE
    xor ecx, ecx
    xor r8d, r8d
    call PLT.timer_init_key
    mov dword [rbx + FDEV_PM_ACTIVE], 1
    mov edi, 1000
    call PLT.__msecs_to_jiffies
    mov rcx, rax
    mov edi, K_WORK_CPU_UNBOUND
    mov rsi, [system_unbound_wq]
    lea rdx, [rbx + FDEV_PM_WORK]
    call PLT.queue_delayed_work_on
.done:
    add rsp, 8
    pop rbx
    kret
kendfunc fermi_pm_idle_start

; void fermi_pm_idle_stop(struct fermi_dev *fdev)
kfunc fermi_pm_idle_stop
    test rdi, rdi
    jz .done
    cmp dword [rdi + FDEV_PM_ACTIVE], 0
    je .done
    mov dword [rdi + FDEV_PM_ACTIVE], 0
    lea rdi, [rdi + FDEV_PM_WORK]
    call PLT.cancel_delayed_work_sync
.done:
    kret
kendfunc fermi_pm_idle_stop

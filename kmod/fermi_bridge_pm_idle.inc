; =============================================================================
; fermi_bridge_pm_idle.inc - Ring-0 Automatic Dynamic PowerMizer Idle & Thermal
; Periodic 1s delayed_work on system_unbound_wq (0 ns added to submit hotpath):
;   * 2s idle in Turbo (1575 MHz / 1.06V) -> Balanced (540 MHz / 0.91V)
;   * 4s idle in Balanced (540 MHz / 0.91V) -> Deep Idle (17 MHz / 0.84V)
;     (keeps XBAR=270 MHz while DP monitors ON; drops XBAR=45 MHz when all OFF)
;   * Background >=75C thermal guard even without new submits
; Strict lock order: acquires ONLY FDEV_PM_LOCK (Level 2), zero nesting!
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
    je .from_turbo
    test ecx, ecx
    jz .from_bal
    cmp eax, GF108_IDLE_DEEP_S
    jb .resched
    mov eax, [r12 + NV_SOR1_PWR]
    or eax, [r12 + NV_SOR2_PWR]
    or eax, [r12 + NV_SOR3_PWR]
    test eax, 1
    jnz .resched                ; monitor ON -> keep XBAR >= 270 MHz (Gate D8)
    mov eax, [r12 + NV_CLK_OUT_DIV_XBR]
    and eax, 0x3F
    cmp eax, 22
    jae .resched
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_PM_MODE], 2
    jne .unlk_resched
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_DEEP_S
    jb .unlk_resched
    mov eax, [r12 + NV_SOR1_PWR]
    or eax, [r12 + NV_SOR2_PWR]
    or eax, [r12 + NV_SOR3_PWR]
    test eax, 1
    jnz .unlk_resched
    mov r8, r12
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    mov ecx, 22                 ; 45 MHz ultra-cool XBAR while all monitors OFF
    call pm_mask32
    jmp .unlk_resched
.from_turbo:
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    cmp edx, GF108_THERM_LIMIT
    jae .drop_bal
    cmp eax, GF108_IDLE_BAL_S
    jb .resched
.drop_bal:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .unlk_resched
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    cmp edx, GF108_THERM_LIMIT
    jb .chk_bal_idle
    inc dword [rbx + FDEV_THROTTLE_CNT]
    call pm_set_balanced_nl
    jmp .unlk_resched
.chk_bal_idle:
    cmp r13, [rbx + FDEV_FENCE_SEQ]
    jne .unlk_resched
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jne .unlk_resched
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_BAL_S
    jb .unlk_resched
    call pm_set_balanced_nl
    jmp .unlk_resched
.from_bal:
    cmp eax, GF108_IDLE_DEEP_S
    jb .resched
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_PM_MODE], 0
    jne .unlk_resched
    cmp r13, [rbx + FDEV_FENCE_SEQ]
    jne .unlk_resched
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jne .unlk_resched
    cmp dword [rbx + FDEV_PM_IDLE_SEC], GF108_IDLE_DEEP_S
    jb .unlk_resched
    call pm_set_deep_idle_nl
    jmp .unlk_resched
.active:
    mov [rbx + FDEV_PM_LAST_SEQ], r13
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .resched
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    cmp edx, GF108_THERM_LIMIT
    jb .resched
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_lock
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .unlk_resched
    mov edx, [r12 + NV_PTHERM_TEMP]
    and edx, 0x1FF
    cmp edx, GF108_THERM_LIMIT
    jb .unlk_resched
    inc dword [rbx + FDEV_THROTTLE_CNT]
    call pm_set_balanced_nl
.unlk_resched:
    lea rdi, [rbx + FDEV_PM_LOCK]
    call PLT.mutex_unlock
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

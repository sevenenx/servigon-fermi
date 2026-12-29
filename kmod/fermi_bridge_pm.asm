; =============================================================================
; fermi_bridge_pm.asm - Pure FASM2 Ring-0 PowerMizer & 75/68C Hysteresis (v6.0.3)
; Owns GF108M GPCPLL/XBARPLL (17 <-> 540 <-> 1575 MHz) & 5-pin GPIO VID under
; strict PFIFO_LOCK(1) -> drain -> PM_LOCK(2). ZERO Ring-3 writes to 0x137xxx!
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PTHERM_TEMP     = 0x020400
NV_GPIO_VID_REG    = 0x00E280
NV_GPIO_VID_MASK   = 0x03030333
NV_CLK_GPCPLL_CFG  = 0x137000
NV_CLK_XBARPLL_CFG = 0x137040
NV_CLK_SSEL        = 0x137100
NV_CLK_OUT_DIV0    = 0x137250
NV_CLK_OUT_DIV_XBR = 0x137258
NV_SOR1_PWR        = 0x61C804
NV_SOR2_PWR        = 0x61D004
NV_SOR3_PWR        = 0x61D804
GF108_THERM_LIMIT  = 75
GF108_THERM_RESUME = 68         ; 7 C thermal hysteresis prevents 74<->75 PLL thrash!
GF108_IDLE_BAL_S   = 2
GF108_IDLE_DEEP_S  = 4
K_TIMER_IRQSAFE    = 0x200000
GF108_VID_TURBO    = 17
GF108_VID_BAL      = 23
GF108_VID_IDLE     = 26
GF108_COEF_GPC1575 = 0x00012309
GF108_COEF_XBAR950 = 0x00023D0D

extrn mutex_lock
extrn mutex_unlock
extrn __udelay
extrn _copy_from_user
extrn _copy_to_user
extrn delayed_work_timer_fn
extrn timer_init_key
extrn system_unbound_wq
extrn queue_delayed_work_on
extrn __msecs_to_jiffies
extrn cancel_delayed_work_sync
extrn fermi_fence_wait_seq

; Direct BAR0 read-modify-write macros (0 retpoline overhead + static MMIO visibility)
macro pm_clr32 bar, reg, clr
    mov eax, [bar + reg]
    and eax, (not (clr))
    mov [bar + reg], eax
    mov eax, [bar + reg]
end macro

macro pm_rmw32 bar, reg, clr, set
    mov eax, [bar + reg]
    and eax, (not (clr))
    or eax, set
    mov [bar + reg], eax
    mov eax, [bar + reg]
end macro

section '.text' executable align 16

; static void pm_drain_pfifo_nl(rbx=fdev) - caller holds FDEV_PFIFO_LOCK!
klfunc pm_drain_pfifo_nl
    mov rsi, [rbx + FDEV_FENCE_SEQ]
    cmp rsi, [rbx + FDEV_COMP_SEQ]
    je .done
    mov rdi, rbx
    mov edx, 2000
    call PLT.fermi_fence_wait_seq
    test eax, eax
    jns .done
    mov rax, [rbx + FDEV_FENCE_SEQ]
    mov [rbx + FDEV_COMP_SEQ], rax
.done:
    kret
kendfunc pm_drain_pfifo_nl

; static int pm_set_vid(r8=bar0, esi=vid 17..26) -> eax (0=ok, -EINVAL)
klfunc pm_set_vid
    cmp esi, GF108_VID_TURBO
    jb .bad
    cmp esi, GF108_VID_IDLE
    ja .bad
    mov ecx, 0x02020222
    test esi, 1
    jz .v1
    or ecx, 0x00000001
.v1:
    test esi, 2
    jz .v2
    or ecx, 0x00000010
.v2:
    test esi, 4
    jz .v3
    or ecx, 0x00000100
.v3:
    test esi, 8
    jz .v4
    or ecx, 0x00010000
.v4:
    test esi, 16
    jz .wr
    or ecx, 0x01000000
.wr:
    pm_rmw32 r8, NV_GPIO_VID_REG, NV_GPIO_VID_MASK, ecx
    mov edi, 250
    call PLT.__udelay
    xor eax, eax
    kret
.bad:
    mov eax, -EINVAL
    kret
kendfunc pm_set_vid

; static int pm_prog_pll(r8=bar0, esi=idx 0|2, edx=coef) -> eax (0=ok, -ETIMEDOUT)
klfunc pm_prog_pll
    push rbx
    push r12
    push r13
    push r14
    mov rbx, r8
    mov r12d, esi
    mov r13d, edx
    mov ecx, r12d
    mov r14d, 1
    shl r14d, cl                ; ssel bit (1 or 4)
    mov eax, [rbx + NV_CLK_SSEL]
    mov ecx, r14d
    not ecx
    and eax, ecx
    mov [rbx + NV_CLK_SSEL], eax
    mov eax, [rbx + NV_CLK_SSEL]
    mov rdx, r12
    shl rdx, 5
    mov eax, [rbx + rdx + NV_CLK_GPCPLL_CFG]
    and eax, (not 0x15)
    mov [rbx + rdx + NV_CLK_GPCPLL_CFG], eax
    mov eax, [rbx + rdx + NV_CLK_GPCPLL_CFG]
    mov [rbx + rdx + NV_CLK_GPCPLL_CFG + 4], r13d
    and eax, (not 0x15)
    or eax, 1
    mov [rbx + rdx + NV_CLK_GPCPLL_CFG], eax
    mov eax, [rbx + rdx + NV_CLK_GPCPLL_CFG]
    mov r13d, 2000              ; up to 2 ms PLL lock
.wlock:
    mov rdx, r12
    shl rdx, 5
    test dword [rbx + rdx + NV_CLK_GPCPLL_CFG], 0x00020000
    jnz .sync
    mov edi, 1
    call PLT.__udelay
    dec r13d
    jnz .wlock
    mov eax, -ETIMEDOUT
    jmp .ret
.sync:
    mov rdx, r12
    shl rdx, 5
    mov eax, [rbx + rdx + NV_CLK_GPCPLL_CFG]
    or eax, 4
    mov [rbx + rdx + NV_CLK_GPCPLL_CFG], eax
    mov eax, [rbx + rdx + NV_CLK_GPCPLL_CFG]
    mov eax, [rbx + r12*4 + NV_CLK_OUT_DIV0]
    and eax, (not 0x00003F00)
    mov [rbx + r12*4 + NV_CLK_OUT_DIV0], eax
    mov eax, [rbx + r12*4 + NV_CLK_OUT_DIV0]
    mov eax, [rbx + NV_CLK_SSEL]
    or eax, r14d
    mov [rbx + NV_CLK_SSEL], eax
    mov eax, [rbx + NV_CLK_SSEL]
    xor eax, eax
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc pm_prog_pll

; int fermi_pm_read_therm(struct fermi_dev *fdev) -> eax = degC
kfunc fermi_pm_read_therm
    xor eax, eax
    test rdi, rdi
    jz .out
    mov rcx, [rdi + FDEV_BAR0]
    test rcx, rcx
    jz .out
    mov eax, [rcx + NV_PTHERM_TEMP]
    and eax, 0x1FF
.out:
    kret
kendfunc fermi_pm_read_therm

include 'fermi_bridge_pm_p2.inc'
kmod_noexec_stack

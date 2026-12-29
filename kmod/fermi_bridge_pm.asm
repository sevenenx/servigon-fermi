; =============================================================================
; fermi_bridge_pm.asm - Pure FASM2 Ring-0 PowerMizer & 75C Thermal Guard (v6.0)
; Owns GF108M GPCPLL/XBARPLL (17 <-> 540 <-> 1575 MHz) & 5-pin GPIO VID under
; FDEV_PM_LOCK (Lock Level 2). ZERO Ring-3 writes to 0x137000..0x137258!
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

section '.text' executable align 16

; static void pm_mask32(r8=bar0, esi=reg, edx=clr, ecx=set)
klfunc pm_mask32
    mov eax, [r8 + rsi]
    not edx
    and eax, edx
    or eax, ecx
    mov [r8 + rsi], eax
    mov eax, [r8 + rsi]
    kret
kendfunc pm_mask32

; static int pm_set_vid(r8=bar0, esi=vid 17..26) -> eax (0=ok, -EINVAL)
klfunc pm_set_vid
    push rbx
    push r12
    cmp esi, GF108_VID_TURBO
    jb .bad
    cmp esi, GF108_VID_IDLE
    ja .bad
    mov rbx, r8
    mov r12d, esi
    mov ecx, 0x02020222
    test r12d, 1
    jz .v1
    or ecx, 0x00000001
.v1:
    test r12d, 2
    jz .v2
    or ecx, 0x00000010
.v2:
    test r12d, 4
    jz .v3
    or ecx, 0x00000100
.v3:
    test r12d, 8
    jz .v4
    or ecx, 0x00010000
.v4:
    test r12d, 16
    jz .wr
    or ecx, 0x01000000
.wr:
    mov r8, rbx
    mov esi, NV_GPIO_VID_REG
    mov edx, NV_GPIO_VID_MASK
    call pm_mask32
    mov edi, 250
    call PLT.__udelay
    xor eax, eax
    jmp .ret
.bad:
    mov eax, -EINVAL
.ret:
    pop r12
    pop rbx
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
    shl r14d, cl                ; ssel bit
    mov esi, NV_CLK_SSEL
    mov edx, r14d
    xor ecx, ecx
    call pm_mask32
    mov eax, r12d
    shl eax, 5
    lea esi, [NV_CLK_GPCPLL_CFG + eax]
    mov r8, rbx
    mov edx, 0x15
    xor ecx, ecx
    call pm_mask32
    mov eax, r12d
    shl eax, 5
    lea esi, [NV_CLK_GPCPLL_CFG + eax + 4]
    mov [rbx + rsi], r13d
    lea esi, [NV_CLK_GPCPLL_CFG + eax]
    mov r8, rbx
    mov edx, 0x15
    mov ecx, 1
    call pm_mask32
    mov r13d, 2000              ; up to 2 ms PLL lock
.wlock:
    mov eax, r12d
    shl eax, 5
    mov eax, [rbx + NV_CLK_GPCPLL_CFG + rax]
    test eax, 0x00020000
    jnz .sync
    mov edi, 1
    call PLT.__udelay
    dec r13d
    jnz .wlock
    mov eax, -ETIMEDOUT
    jmp .ret
.sync:
    mov eax, r12d
    shl eax, 5
    lea esi, [NV_CLK_GPCPLL_CFG + eax]
    mov r8, rbx
    mov edx, 4
    mov ecx, 4
    call pm_mask32
    lea esi, [NV_CLK_OUT_DIV0 + r12*4]
    mov r8, rbx
    mov edx, 0x00003F00
    xor ecx, ecx
    call pm_mask32
    mov r8, rbx
    mov esi, NV_CLK_SSEL
    mov edx, r14d
    mov ecx, r14d
    call pm_mask32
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
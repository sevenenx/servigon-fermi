; =============================================================================
; fermi_bridge_irq.asm - Pure FASM2 Ring-0 Hardware MSI Engine & Storm Guard
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PMC_INTR_0     = 0x000100
NV_PMC_INTR_1     = 0x000104
NV_PMC_INTR_EN_0  = 0x000140
NV_PMC_INTR_EN_1  = 0x000144
NV_PMC_INTR_MSK_0 = 0x000640
NV_PMC_INTR_MSK_1 = 0x000644
NV_XVE_MSI_REARM  = 0x088068
NV_PGRAPH_INTR    = 0x400100
NV_PGRAPH_NS_INTR = 0x400120
NV_PGRAPH_NS_EN   = 0x400124
NV_PGRAPH_INTR_EN = 0x40013C
NV_PMC_GR_BIT     = 0x00001000

extrn __wake_up
extrn ___ratelimit
extrn _dev_warn

section '.rodata' align 8
klobj str_storm
    db 'fermi_bridge: MSI storm guard disarmed (s0=0x%x s1=0x%x)', 10, 0
kendobj str_storm
klobj str_isr_fn
    db 'fermi_bridge_isr', 0
kendobj str_isr_fn

section '.data' writeable align 8
klobj storm_rs
    dd 0                        ; lock (raw_spinlock_t = 0)
    dd K_RATELIMIT_INTVL        ; interval
    dd K_RATELIMIT_BURST        ; burst
    db (SZ_RATELIMIT_STATE - 12) dup 0
kendobj storm_rs

section '.text' executable align 16

; int fermi_bridge_irq_set(struct fermi_dev *fdev, int enable, u32 mode)
kfunc fermi_bridge_irq_set
    test rdi, rdi
    jz .enodev
    mov rax, [rdi + FDEV_BAR0]
    test rax, rax
    jz .enodev
    and edx, 3
    mov ecx, 3
    test edx, edx
    cmovz edx, ecx              ; m = mode ? (mode & 3) : 3
    test esi, esi
    jnz .enable
    mov dword [rdi + FDEV_IRQ_ARMED], 0
    mov dword [rax + NV_PMC_INTR_EN_0], 0
    mov dword [rax + NV_PMC_INTR_EN_1], 0
    mov ecx, [rax + NV_PMC_INTR_EN_0]
    xor eax, eax
    kret
.enable:
    cmp dword [rdi + FDEV_MSI_EN], 0
    je .enodev
    mov [rdi + FDEV_IRQ_MODE], edx
    mov dword [rdi + FDEV_SPURIOUS], 0
    mov dword [rax + NV_PMC_INTR_EN_0], 0
    mov dword [rax + NV_PMC_INTR_EN_1], 0
    xor ecx, ecx
    mov r8d, NV_PMC_GR_BIT
    test edx, 1
    cmovnz ecx, r8d
    mov [rax + NV_PMC_INTR_MSK_0], ecx
    xor ecx, ecx
    test edx, 2
    cmovnz ecx, r8d
    mov [rax + NV_PMC_INTR_MSK_1], ecx
    mov dword [rax + NV_PGRAPH_INTR], 0xFFFFFFFF
    mov dword [rax + NV_PGRAPH_NS_INTR], 0xFFFFFFFF
    mov ecx, edx
    and ecx, 1
    mov [rax + NV_PGRAPH_INTR_EN], ecx
    mov r8d, edx
    and r8d, 2
    mov [rax + NV_PGRAPH_NS_EN], r8d
    mov dword [rdi + FDEV_IRQ_ARMED], 1
    mov [rax + NV_PMC_INTR_EN_0], ecx
    shr r8d, 1
    mov [rax + NV_PMC_INTR_EN_1], r8d
    mov byte [rax + NV_XVE_MSI_REARM], 0xFF
    xor eax, eax
    kret
.enodev:
    mov eax, -ENODEV
    kret
kendfunc fermi_bridge_irq_set

; irqreturn_t fermi_bridge_isr(int irq, void *data)
kfunc fermi_bridge_isr
    push rbx
    push r12
    push r13
    mov rbx, rsi                ; fdev
    mov r8, [rbx + FDEV_BAR0]
    test r8, r8
    jz .none
    mov r12d, [r8 + NV_PMC_INTR_0]
    mov r13d, [r8 + NV_PMC_INTR_1]
    mov eax, r12d
    or eax, r13d
    jz .none
    mov dword [r8 + NV_PMC_INTR_EN_0], 0
    mov dword [r8 + NV_PMC_INTR_EN_1], 0
    xor ecx, ecx                ; g0
    xor edx, edx                ; g1
    test r12d, NV_PMC_GR_BIT
    jz .chk_g1
    mov ecx, [r8 + NV_PGRAPH_INTR]
    test ecx, ecx
    jz .chk_g1
    mov [r8 + NV_PGRAPH_INTR], ecx
.chk_g1:
    test r13d, NV_PMC_GR_BIT
    jz .chk_non_gr
    mov edx, [r8 + NV_PGRAPH_NS_INTR]
    test edx, edx
    jz .chk_non_gr
    mov [r8 + NV_PGRAPH_NS_INTR], edx
.chk_non_gr:
    test r12d, not NV_PMC_GR_BIT
    jz .chk_non_gr1
    mov dword [r8 + NV_PMC_INTR_MSK_0], NV_PMC_GR_BIT
.chk_non_gr1:
    test r13d, not NV_PMC_GR_BIT
    jz .save_last
    mov dword [r8 + NV_PMC_INTR_MSK_1], NV_PMC_GR_BIT
.save_last:
    mov eax, r12d
    and eax, 0xFFFF
    mov esi, r13d
    shl esi, 16
    or eax, esi
    mov [rbx + FDEV_LAST_INTR], eax
    or ecx, edx
    jz .spurious
    mov dword [rbx + FDEV_SPURIOUS], 0
    lock inc qword [rbx + FDEV_IRQ_CNT]
    jmp .rearm
.spurious:
    mov eax, 1
    lock xadd [rbx + FDEV_SPURIOUS], eax
    inc eax
    cmp eax, 256
    jle .rearm
    mov dword [rbx + FDEV_IRQ_ARMED], 0
    lea rdi, [storm_rs]
    lea rsi, [str_isr_fn]
    call PLT.___ratelimit
    test eax, eax
    jz .wake_done
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_storm]
    mov edx, r12d
    mov ecx, r13d
    xor eax, eax
    call PLT._dev_warn
    jmp .wake_done

include 'fermi_bridge_irq_p2.inc'

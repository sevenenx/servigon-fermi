; =============================================================================
; fermi_bridge_pfifo.asm - Pure FASM2 Ring-0 PFIFO Submit, Fence & Watchdog
; Zero-daemon direct GPFIFO doorbell, adaptive fast-spin + direct kernel MSI
; FDEV_IRQ_WQ wakeup (<= 5-8 us roundtrip), and automatic <10ms channel heal!
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PMC_BOOT_0         = 0x000000
NV_PFIFO_INTR         = 0x002100
NV_PFIFO_PREEMPT      = 0x002634
NV_PFIFO_CH_BASE      = 0x003000
NV_XVE_MSI_REARM      = 0x088068
NV_USERD_IB_PUT       = 0x00008C
FD_BAR1_GP_OFF        = 0x010000
FD_BAR1_TS_OFF        = 0x141000
FD_BAR1_3DPB_OFF      = 0x1E0000
FD_VA_TS              = 0x20141000
FD_VA_3D_PB           = 0x201E0000
NV90C0_QUERY_INTR_BIT = 0x00100003

extrn mutex_lock
extrn mutex_unlock
extrn _copy_from_user
extrn _copy_to_user
extrn __msecs_to_jiffies
extrn init_wait_entry
extrn prepare_to_wait_event
extrn finish_wait
extrn schedule_timeout
extrn __udelay
extrn fermi_bridge_irq_set
extrn fermi_pm_boost_turbo_locked
extrn fermi_compute_claim_nl
extrn fermi_mmu_tlb_flush_ch0
extrn _dev_warn

section '.rodata' align 8
klobj str_rec_mismatch
    db 'fermi_bridge: WARNING: Ch0/fence PTE mismatch detected on recovery, restored (resets=%u)', 10, 0
kendobj str_rec_mismatch
klobj str_rec_wdog
    db 'fermi_bridge: WARNING: PFIFO watchdog recovery #%u (fence PTE refreshed)', 10, 0
kendobj str_rec_wdog

section '.text' executable align 16

; static void pfifo_emit_ts(rdi=pb_cur, rdx=va, ecx=seq, r8d=with_msi) -> rax=next
klfunc pfifo_emit_ts
    ; INC(subch=0 COMPUTE, mthd=0x1B00 QUERY_ADDR_HIGH, cnt=4) = 0x200406C0
    mov dword [rdi + 0], 0x200406C0
    mov rax, rdx
    shr rax, 32
    mov dword [rdi + 4], eax
    mov dword [rdi + 8], edx
    mov dword [rdi + 12], ecx
    mov dword [rdi + 16], 0
    lea rax, [rdi + 20]
    test r8d, r8d
    jz .done
    ; INC(subch=0 COMPUTE, mthd=0x1B0C QUERY_GET, cnt=1) = 0x200106C3
    mov dword [rax + 0], 0x200106C3
    mov dword [rax + 4], NV90C0_QUERY_INTR_BIT
    add rax, 8
.done:
    kret
kendfunc pfifo_emit_ts

; int fermi_fence_wait_seq(struct fermi_dev *fdev, u32 target_seq, u32 timeout_ms)
; Zero-PCIe-read L1/L3 coherent SYSRAM spin -> direct kernel MSI FDEV_IRQ_WQ!
kfunc fermi_fence_wait_seq
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 80                 ; [rsp]=wq(48B), [rsp+48]=min_irq, [rsp+56]=ts_cpu, [rsp+64]=slp
    mov rbx, rdi
    mov r12d, esi               ; target_seq
    mov r13d, edx               ; timeout_ms
    mov r8, [rbx + FDEV_FENCE_CPU]
    mov ecx, 32768              ; ~100 us pure L1 cache spin (0 PCIe reads!)
    test r8, r8
    jnz .got_ts
    mov r8, [rbx + FDEV_BAR1]
    test r8, r8
    jz .enodev
    add r8, FD_BAR1_TS_OFF
    mov ecx, 2048               ; fallback VRAM BAR1 spin
.got_ts:
    mov [rsp + 56], r8
.fast:
    mov eax, [r8 + 16]
    sub eax, r12d
    jns .ok
    pause
    dec ecx
    jnz .fast
    lea eax, [r13 - 1]
    cmp eax, 9999
    jbe .tmo_ok
    mov r13d, 2000
.tmo_ok:
    mov edi, r13d
    call PLT.__msecs_to_jiffies
    mov r14, rax                ; rem jiffies
    lea rdi, [rsp]
    xor esi, esi
    call PLT.init_wait_entry
.wait_lp:
    mov r8, [rsp + 56]
    mov eax, [r8 + 16]
    sub eax, r12d
    jns .fin_ok                 ; ALWAYS finish_wait() after init_wait_entry (no stack UAF in irq_wq!)
    mov r9, [rbx + FDEV_BAR0]
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    je .prep
    mov byte [r9 + NV_XVE_MSI_REARM], 0xFF
.prep:
    mov rax, [rbx + FDEV_IRQ_CNT]
    mov [rsp + 48], rax
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [rsp]
    mov edx, K_TASK_UNINT       ; uninterruptible <=2s HW fence wait (never unpin live DMA!)
    call PLT.prepare_to_wait_event
    mov r15, rax
    mov r8, [rsp + 56]
    mov eax, [r8 + 16]
    sub eax, r12d
    jns .fin_ok
    test r15, r15
    jnz .fin_sig
    test r14, r14
    jz .fin_tmo
    mov rax, [rbx + FDEV_IRQ_CNT]
    cmp rax, [rsp + 48]
    ja .fin_recheck
    mov rdi, r14
    cmp rdi, 2                  ; max 2-jiffy slice handles non-MSI fast-sync safely too
    jbe .do_slp
    mov edi, 2
.do_slp:
    mov [rsp + 64], rdi
    call PLT.schedule_timeout
    mov rcx, [rsp + 64]
    sub rcx, rax
    sub r14, rcx
    jmp .wait_lp
.fin_recheck:
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [rsp]
    call PLT.finish_wait
    jmp .wait_lp
.fin_sig:
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [rsp]
    call PLT.finish_wait
    mov eax, r15d
    jmp .ret
.fin_tmo:
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [rsp]
    call PLT.finish_wait
    mov eax, -ETIMEDOUT
    jmp .ret
.fin_ok:
    lea rdi, [rbx + FDEV_IRQ_WQ]
    lea rsi, [rsp]
    call PLT.finish_wait
.ok:
    cmp r12, [rbx + FDEV_COMP_SEQ]
    jbe .ok_ret
    mov [rbx + FDEV_COMP_SEQ], r12 ; monotonic advance only!
.ok_ret:
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    add rsp, 80
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_fence_wait_seq

include 'fermi_bridge_pfifo_p2.inc'
kmod_noexec_stack
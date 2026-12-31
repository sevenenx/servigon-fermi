; =============================================================================
; fermi_bridge_pfifo_p4.inc - Self-Healing Recovery & Submit IOCTL Wrapper (v6.2)
; =============================================================================

; int pfifo_heal_pte_ch0_cold(rdi=fdev) -> eax (1=mismatch detected & restored, 0=ok)
; Cold watchdog-only helper: self-heals host-RAM fence PTE (0x7FBFF000) & Ch0 (0x003000).
kfunc pfifo_heal_pte_ch0_cold
    push rbx
    push r12
    mov rbx, rdi
    xor r12d, r12d
    cmp qword [rbx + FDEV_FENCE_CPU], 0
    je .chk_ch0
    mov rcx, [rbx + FDEV_FENCE_DMA]
    test rcx, rcx
    jz .chk_ch0
    mov r9, [rbx + FDEV_BAR1]
    test r9, r9
    jz .chk_ch0
    shr rcx, 12
    and rcx, 0x0FFFFFFF
    shl rcx, 4
    mov rdx, 0x0000000500000001 ; GF100_TARGET_SYS_SNOOP(2) | VOL | PRESENT
    or rcx, rdx
    cmp qword [r9 + FERMI_FENCE_SPT_OFF], rcx
    je .wr_pte
    mov r12d, 1
    inc dword [rbx + FDEV_PTE_HEAL_CNT]
.wr_pte:
    mov [r9 + FERMI_FENCE_SPT_OFF], rcx
    sfence
    mov rax, [r9 + FERMI_FENCE_SPT_OFF]
    lfence
    mov rdi, [rbx + FDEV_BAR0]
    call PLT.fermi_mmu_tlb_flush_ch0
.chk_ch0:
    mov r8, [rbx + FDEV_BAR0]
    mov edx, [rbx + FDEV_CH0_BIND]
    test edx, edx
    jz .done
    mov eax, [r8 + NV_PFIFO_CH_BASE]
    test eax, 0x80000000
    jnz .done
    mov [r8 + NV_PFIFO_CH_BASE], edx
    mov dword [r8 + NV_PFIFO_CH_BASE + 4], 0x001F0001
    mov r12d, 1
    inc dword [rbx + FDEV_PTE_HEAL_CNT]
.done:
    mov eax, r12d
    pop r12
    pop rbx
    kret
kendfunc pfifo_heal_pte_ch0_cold

; void pfifo_recover_nl(rdi=fdev) - Ring-0 watchdog + self-healing fence-PTE & Ch0 bind
kfunc pfifo_recover_nl
    push rbx
    push r12
    mov rbx, rdi
    xor r12d, r12d
    test rbx, rbx
    jz .done
    mov r8, [rbx + FDEV_BAR0]
    test r8, r8
    jz .done
    mov dword [r8 + 0x040108], 0xFFFFFFFF ; ack PBDMA0_INTR_0
    mov dword [r8 + NV_PFIFO_INTR], 0xFFFFFFFF
    mov dword [r8 + 0x400100], 0xFFFFFFFF ; ack PGRAPH stall intr (e.g. illegal class)
    mov rdi, rbx
    call pfifo_heal_pte_ch0_cold
    mov r12d, eax
    cmp dword [rbx + FDEV_MSI_EN], 0
    je .cnt
    mov rdi, rbx
    mov esi, 1
    xor edx, edx
    call PLT.fermi_bridge_irq_set
.cnt:
    mov dword [rbx + FDEV_IB_PUT], 0xFFFFFFFF ; re-sync HW IB_PUT after recovery
    mov rax, [rbx + FDEV_FENCE_SEQ]
    mov [rbx + FDEV_COMP_SEQ], rax ; clear abandoned fence so next submit & PM idle recover
    inc dword [rbx + FDEV_RESET_CNT]
    mov rdi, [rbx + FDEV_PDEV]
    test rdi, rdi
    jz .done
    add rdi, OFF_PCI_DEV_DEV
    lea rsi, [str_rec_wdog]
    lea rcx, [str_rec_mismatch]
    test r12d, r12d
    cmovnz rsi, rcx
    mov edx, [rbx + FDEV_RESET_CNT]
    xor eax, eax
    call PLT._dev_warn
.done:
    pop r12
    pop rbx
    kret
kendfunc pfifo_recover_nl

; long fermi_ioctl_submit(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_submit
    push rbx
    push r12
    sub rsp, 64
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_SUBMIT
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_submit_exec
    mov ebx, eax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_SUBMIT
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    movsxd rax, ebx
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 64
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_submit

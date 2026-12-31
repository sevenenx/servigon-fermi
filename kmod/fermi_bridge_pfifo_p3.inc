; =============================================================================
; fermi_bridge_pfifo_p3.inc - Ultra-Fast Ring-0 Zero-Daemon Submit & IOCTL (v6.1)
; Inline turbo steady-state check, L1 stack-buffered <=64dw 64-bit WC burst,
; inline PTIMER emit & inline L1 coherent fence spin (0 fastpath PCIe reads!).
; =============================================================================

; int fermi_submit_exec(rdi=kreq, rdx=ctx)
kfunc fermi_submit_exec
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 280                ; [0]=slot_off,[8]=ts_va,[16]=ts_cpu,[24]=pb_src/ctx,[32..287]=fast_pb
    mov r12, rdi
    mov [rsp + 24], rdx         ; save ctx for exclusive compute ownership check
    mov rbx, [rdx + FCTX_FDEV]
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR1], 0
    je .enodev
    cmp qword [rbx + FDEV_PB_BUF], 0
    je .enodev
    mov r13d, [r12 + USUB_PB_DWORDS]
    lea eax, [r13d - 1]
    cmp eax, FERMI_PB_MAX_DWORDS - 1
    ja .einval
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov rdi, rbx
    mov rsi, [rsp + 24]
    call PLT.fermi_compute_claim_nl
    test eax, eax
    js .unlk_ebusy
    test dword [r12 + USUB_FLAGS], 2
    jnz .skip_boost
    ; v6.1 hotpath: inline steady-state turbo check (saves retpoline on 63/64 submits!)
    mov dword [rbx + FDEV_PM_IDLE_SEC], 0
    cmp dword [rbx + FDEV_PM_MODE], 1
    jne .do_boost
    test byte [rbx + FDEV_LAUNCHES], 63
    jnz .skip_boost
.do_boost:
    mov rdi, rbx
    call PLT.fermi_pm_boost_turbo_locked
.skip_boost:
    mov rax, [rbx + FDEV_FENCE_SEQ]
    sub rax, [rbx + FDEV_COMP_SEQ]
    cmp rax, 12                 ; backpressure guard on 8-slot 3D_PB ring
    jb .bp_ok
    mov rdi, rbx
    mov rsi, [rbx + FDEV_FENCE_SEQ]
    mov edx, 2000
    call fermi_fence_wait_seq
    test eax, eax
    js .sub_tmo
.bp_ok:
    lea rdi, [rsp + 32]         ; L1-hot stack buffer for <=64 dwords (100% of launches!)
    cmp r13d, 64
    jbe .cp_go
    mov rdi, [rbx + FDEV_PB_BUF]
.cp_go:
    mov [rsp + 24], rdi
    mov rsi, [r12 + USUB_PB_PTR]
    mov edx, r13d
    shl edx, 2
    call PLT._copy_from_user
    test rax, rax
    jnz .unlk_efault
    mov r15, [rbx + FDEV_FENCE_SEQ]
    add r15, 2
    mov [rbx + FDEV_FENCE_SEQ], r15
    mov r8, [rbx + FDEV_BAR1]
    mov rax, [rbx + FDEV_FENCE_CPU]
    mov edx, FERMI_FENCE_GTT_VA
    test rax, rax
    jnz .ts_ok
    lea rax, [r8 + FD_BAR1_TS_OFF]
    mov edx, FD_VA_TS
.ts_ok:
    mov [rsp + 8], rdx
    mov [rsp + 16], rax
    mov eax, [rbx + FDEV_PB_SLOT]
    mov ecx, eax
    inc ecx
    and ecx, 7
    mov [rbx + FDEV_PB_SLOT], ecx
    shl eax, 14                 ; rotating 8 x 16 KiB PB ring
    mov [rsp + 0], rax
    lea rdi, [r8 + FD_BAR1_3DPB_OFF + rax]
    ; Inline start PTIMER timestamp emit (saves 1 retpoline!)
    mov dword [rdi + 0], 0x200406C0
    mov dword [rdi + 4], 0
    mov dword [rdi + 8], edx
    lea ecx, [r15d - 1]
    mov dword [rdi + 12], ecx
    mov dword [rdi + 16], 0
    add rdi, 20
    ; 64-bit WC burst copy (2x fewer PCIe write transactions than rep movsd!)
    mov rsi, [rsp + 24]
    mov ecx, r13d
    shr ecx, 1
    rep movsq
    test r13d, 1
    jz .end_ts
    movsd
.end_ts:
    mov rdx, [rsp + 8]
    add rdx, 16
    mov dword [rdi + 0], 0x200406C0
    mov dword [rdi + 4], 0
    mov dword [rdi + 8], edx
    mov dword [rdi + 12], r15d
    mov dword [rdi + 16], 0
    add rdi, 20
    test dword [r12 + USUB_FLAGS], 1
    jnz .want_msi
    cmp r13d, 8
    jbe .ring_it
.want_msi:
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    je .ring_it
    mov dword [rdi + 0], 0x200106C3
    mov dword [rdi + 4], NV90C0_QUERY_INTR_BIT
    add rdi, 8
.ring_it:
    mov rdx, [rsp + 0]
    lea rcx, [r8 + FD_BAR1_3DPB_OFF + rdx]
    sub rdi, rcx
    shr edi, 2
    mov esi, edi
    add edx, FD_VA_3D_PB
    call pfifo_ring_nl
    mov [r12 + USUB_FENCE_SEQ], r15
    mov qword [r12 + USUB_GPU_NS], 0
    mov dword [r12 + USUB_STATUS], 0
    test dword [r12 + USUB_FLAGS], 1
    jnz .sub_done
    ; Inline L1 coherent SYSRAM fast-spin (saves fermi_fence_wait_seq call on sub-15us ops!)
    mov r8, [rbx + FDEV_FENCE_CPU]
    test r8, r8
    jz .slow_wait
    mov ecx, 4096
.fspin:
    mov eax, [r8 + 16]
    sub eax, r15d
    jns .fast_hit
    pause
    dec ecx
    jnz .fspin
.slow_wait:
    mov rdi, rbx
    mov esi, r15d
    mov edx, [r12 + USUB_WAIT_MS]
    call fermi_fence_wait_seq
    test eax, eax
    js .sub_tmo
    mov r8, [rsp + 16]
    jmp .got_ns
.fast_hit:
    mov [rbx + FDEV_COMP_SEQ], r15
.got_ns:
    mov rax, [r8 + 24]
    sub rax, [r8 + 8]
    mov [r12 + USUB_GPU_NS], rax
    add [rbx + FDEV_GPU_NS], rax
.sub_done:
    inc qword [rbx + FDEV_LAUNCHES]
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    jmp .ret
.sub_tmo:
    mov dword [r12 + USUB_STATUS], -ETIMEDOUT
    mov rdi, rbx
    call pfifo_recover_nl
    mov eax, -ETIMEDOUT
.unlk_ebusy:
    mov r13d, eax
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, r13d
    jmp .ret
.unlk_efault: mov eax, -EFAULT
    jmp .unlk_ebusy
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret:
    add rsp, 280
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_submit_exec

include 'fermi_bridge_pfifo_p4.inc'

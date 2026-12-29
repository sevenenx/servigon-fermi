; =============================================================================
; fermi_bridge_pfifo_p3.inc - Ring-0 Zero-Daemon Submit Exec & IOCTL (v6.0)
; =============================================================================

; int fermi_submit_exec(rdi=kreq, rdx=ctx)
kfunc fermi_submit_exec
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=slot_off, [rsp+8]=ts_va, [rsp+16]=ts_cpu
    mov r12, rdi
    mov rbx, [rdx + FCTX_FDEV]
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR1], 0
    je .enodev
    cmp qword [rbx + FDEV_PB_BUF], 0
    je .enodev
    mov r13d, [r12 + USUB_PB_DWORDS]
    test r13d, r13d
    jz .einval
    cmp r13d, FERMI_PB_MAX_DWORDS
    ja .einval
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    test dword [r12 + USUB_FLAGS], 2
    jnz .skip_boost
    mov rdi, rbx
    call PLT.fermi_pm_boost_turbo_locked
.skip_boost:
    ; Backpressure guard: never overwrite an in-flight slot in the 8-slot 3D_PB ring!
    mov rax, [rbx + FDEV_FENCE_SEQ]
    sub rax, [rbx + FDEV_COMP_SEQ]
    cmp rax, 12                 ; >= 6 async submits (2 seq each) in flight -> drain
    jb .bp_ok
    mov rdi, rbx
    mov rsi, [rbx + FDEV_FENCE_SEQ]
    mov edx, 2000
    call fermi_fence_wait_seq
    test eax, eax
    js .sub_tmo
.bp_ok:
    mov rdi, [rbx + FDEV_PB_BUF]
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
    shl eax, 14                 ; rotating 8 x 16 KiB PB ring (async-safe!)
    mov [rsp + 0], rax
    lea rdi, [r8 + FD_BAR1_3DPB_OFF + rax]
    mov rdx, [rsp + 8]
    lea ecx, [r15d - 1]
    xor r8d, r8d
    call pfifo_emit_ts
    mov rdi, rax
    mov rsi, [rbx + FDEV_PB_BUF]
    mov ecx, r13d
    rep movsd
    mov rdx, [rsp + 8]
    add rdx, 16
    mov ecx, r15d
    xor r8d, r8d                ; skip hard-IRQ on tiny <=8 dword sync submits!
    test dword [r12 + USUB_FLAGS], 1
    jnz .want_msi
    cmp r13d, 8
    jbe .emit_end
.want_msi:
    mov r8d, [rbx + FDEV_IRQ_ARMED]
.emit_end:
    call pfifo_emit_ts
    mov r8, [rbx + FDEV_BAR1]
    mov rdx, [rsp + 0]
    lea rcx, [r8 + FD_BAR1_3DPB_OFF + rdx]
    sub rax, rcx
    shr eax, 2
    mov esi, eax
    add edx, FD_VA_3D_PB
    call pfifo_ring_nl
    mov [r12 + USUB_FENCE_SEQ], r15
    mov qword [r12 + USUB_GPU_NS], 0
    mov dword [r12 + USUB_STATUS], 0
    test dword [r12 + USUB_FLAGS], 1
    jnz .sub_done
    mov rdi, rbx
    mov esi, r15d
    mov edx, [r12 + USUB_WAIT_MS]
    call fermi_fence_wait_seq
    test eax, eax
    js .sub_tmo
    mov r8, [rsp + 16]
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
    call pfifo_recover_nl
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, -ETIMEDOUT
    jmp .ret
.unlk_efault:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, -EFAULT
    jmp .ret
.enodev:
    mov eax, -ENODEV
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_submit_exec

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
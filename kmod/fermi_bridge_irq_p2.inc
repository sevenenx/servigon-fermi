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
.rearm:
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    je .wake_done
    mov r8, [rbx + FDEV_BAR0]
    mov eax, [rbx + FDEV_IRQ_MODE]
    test eax, eax
    mov ecx, 3
    cmovz eax, ecx
    mov ecx, eax
    and ecx, 1
    mov [r8 + NV_PMC_INTR_EN_0], ecx
    shr eax, 1
    and eax, 1
    mov [r8 + NV_PMC_INTR_EN_1], eax
    mov byte [r8 + NV_XVE_MSI_REARM], 0xFF
.wake_done:
    ; Dispatch real hardware NV_PDISP VBlank to DRM CRTCs (100% hard-IRQ safe!)
    test r14d, r14d
    jz .chk_wq
    mov r12, [rbx + FDEV_KMS]
    test r12, r12
    jz .chk_wq
    test r14d, 4
    jz .vbl_h1
    cmp dword [r12 + KMS_HEADS + HEAD_VBL_ON], 0
    je .vbl_h1
    mov byte [r12 + KMS_HEADS + HEAD_HW_VBL_SEEN], 1
    lea rdi, [r12 + KMS_HEADS + HEAD_CRTC]
    call PLT.drm_crtc_handle_vblank
.vbl_h1:
    test r14d, 8
    jz .chk_wq
    cmp dword [r12 + KMS_HEADS + SZ_HEAD_CTX + HEAD_VBL_ON], 0
    je .chk_wq
    mov byte [r12 + KMS_HEADS + SZ_HEAD_CTX + HEAD_HW_VBL_SEEN], 1
    lea rdi, [r12 + KMS_HEADS + SZ_HEAD_CTX + HEAD_CRTC]
    call PLT.drm_crtc_handle_vblank
.chk_wq:
    test r15d, r15d
    jz .handled
    lea rdi, [rbx + FDEV_IRQ_WQ]
    mov esi, (K_TASK_INT or K_TASK_UNINT) ; TASK_NORMAL: wakes both IRQ & DMA fence waiters!
    xor edx, edx
    xor ecx, ecx
    call PLT.__wake_up
.handled:
    mov eax, 1                  ; IRQ_HANDLED
    jmp .ret
.none:
    xor eax, eax                ; IRQ_NONE
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_bridge_isr

kmod_noexec_stack

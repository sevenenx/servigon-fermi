    xor eax, eax
    test r10d, r10d
    jz .set_bu
    mov eax, r9d
    sub eax, ecx
    sub eax, 2
    imul rax, r8
    imul rax, 1000
    xor edx, edx
    div r10
.set_bu:
    mov [rsp + EM_BLANKUS], eax
    mov rax, [rbx + HEAD_KMS]
    mov rdi, [rax + KMS_FDEV]
    call PLT.fermi_pm_ensure_scanout_clk
    mov r8d, [rsp + EM_HACTIVE]
    shl r8d, 2
    mov rax, [rbx + HEAD_PLANE + OFF_PLANE_STATE]
    test rax, rax
    jz .do_ms
    mov rax, [rax + OFF_PS_FB]
    test rax, rax
    jz .do_ms
    mov r8d, [rax + OFF_FB_PITCH0]
.do_ms:
    mov rax, [rbx + HEAD_KMS]
    mov rdi, [rax + KMS_FDEV]
    movzx esi, byte [rbx + HEAD_ID]
    lea rdx, [r14 + CONN_PORT]
    mov rcx, rsp
    call PLT.fermi_evo_modeset
    test eax, eax
    jnz .no_ms
    mov al, [r14 + CONN_PORT + DP_SOR_IDX]
    mov [rbx + HEAD_ACT_SOR], al
    mov rdi, rbx
    call PLT.drm_crtc_vblank_on ; ONLY enable vblank AFTER hardware modeset succeeded!
    jmp .en_done
.no_ms:
    mov byte [rbx + HEAD_ACT_SOR], 0
    mov byte [rbx + HEAD_HW_VBL_MODE], 0
.en_done:
    add rsp, 64
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_crtc_enable

; void fermi_crtc_disable(crtc, st)
kfunc fermi_crtc_disable
    push rbx
    mov rbx, rdi
    mov dword [rbx + HEAD_VBL_ON], 0
    lea rdi, [rbx + HEAD_VBL_TIMER]
    call PLT.hrtimer_cancel
    mov rdi, rbx
    call PLT.drm_crtc_vblank_off
    movzx edx, byte [rbx + HEAD_ACT_SOR]
    test edx, edx
    jz .done
    mov byte [rbx + HEAD_ACT_SOR], 0
    mov rax, [rbx + HEAD_KMS]
    mov rdi, [rax + KMS_FDEV]
    movzx esi, byte [rbx + HEAD_ID]
    call PLT.fermi_evo_disable_head
.done:
    pop rbx
    kret
kendfunc fermi_crtc_disable

; void fermi_crtc_flush(crtc, st) - VBlank-synced flip event arming (v6.1)!
kfunc fermi_crtc_flush
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov rdi, [rbx + OFF_CRTC_DEV]
    add rdi, OFF_DRM_EVLOCK
    call PLT._raw_spin_lock_irqsave
    mov r12, rax
    mov rax, [rbx + OFF_CRTC_STATE]
    mov r13, [rax + OFF_CS_EVENT]
    test r13, r13
    jz .unlock
    mov qword [rax + OFF_CS_EVENT], 0
    cmp dword [rbx + HEAD_VBL_ON], 0
    je .send_now
    mov rdi, rbx
    call PLT.drm_crtc_vblank_get
    test eax, eax
    jnz .send_now
    mov rdi, rbx
    mov rsi, r13
    call PLT.drm_crtc_arm_vblank_event
    jmp .unlock
.send_now:
    mov rdi, rbx
    mov rsi, r13
    call PLT.drm_crtc_send_vblank_event
.unlock:
    mov rdi, [rbx + OFF_CRTC_DEV]
    add rdi, OFF_DRM_EVLOCK
    mov rsi, r12
    call PLT._raw_spin_unlock_irqrestore
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_crtc_flush

; int fermi_vbl_en(crtc) - Hardware NV_PDISP VBlank MSI + 35ms hrtimer watchdog!
; If hardware head is inactive (HEAD_ACT_SOR==0), no_evo, or no MSI -> pure 16.67ms hrtimer!
kfunc fermi_vbl_en
    mov dword [rdi + HEAD_VBL_ON], 1
    cmp byte [rdi + HEAD_ACT_SOR], 0
    je .sw_vbl                  ; NEVER wait for HW VBlank on a powered-off head!
    mov rax, [rdi + HEAD_KMS]
    mov rdx, [rax + KMS_FDEV]
    cmp dword [rdx + FDEV_MSI_EN], 0
    je .sw_vbl
    cmp dword [rdx + FDEV_EVO_RDY], 0
    je .sw_vbl
    mov r8, [rdx + FDEV_BAR0]
    test r8, r8
    jz .sw_vbl
    mov byte [rdi + HEAD_HW_VBL_SEEN], 0
    mov byte [rdi + HEAD_HW_VBL_MODE], 1
    movzx ecx, byte [rdi + HEAD_ID]
    mov eax, 1
    shl eax, cl
    lock or [rdx + FDEV_VBL_MASK], eax
    mov esi, 4
    shl esi, cl                 ; 0x04 = Head 0 VBlank, 0x08 = Head 1 VBlank
    mov [r8 + 0x610024], esi    ; clear stale pending VBlank W1C
    or [r8 + 0x61002C], esi     ; enable Head VBlank in NV_PDISP_INTR_EN_1
    cmp dword [rdx + FDEV_MODESET_BUSY], 0
    jne .start_wd
    or dword [r8 + 0x000640], 0x04000000 ; NV_PMC_PDISP_BIT in NV_PMC_INTR_MSK_0
    mov dword [r8 + 0x000140], 1
    mov byte [r8 + 0x088068], 0xFF
.start_wd:
    add rdi, HEAD_VBL_TIMER
    mov esi, FERMI_VBLANK_WD_NS ; 35ms watchdog guarantees 0 flip_done timeouts!
    xor edx, edx
    mov ecx, K_HRTIMER_REL
    call PLT.hrtimer_start_range_ns
    xor eax, eax
    kret
.sw_vbl:
    mov byte [rdi + HEAD_HW_VBL_MODE], 0
    add rdi, HEAD_VBL_TIMER
    mov esi, FERMI_VBLANK_NS
    xor edx, edx
    mov ecx, K_HRTIMER_REL
    call PLT.hrtimer_start_range_ns
    xor eax, eax
    kret
kendfunc fermi_vbl_en

; void fermi_vbl_dis(crtc)
kfunc fermi_vbl_dis
    mov dword [rdi + HEAD_VBL_ON], 0
    mov byte [rdi + HEAD_HW_VBL_MODE], 0
    mov byte [rdi + HEAD_HW_VBL_SEEN], 0
    mov rax, [rdi + HEAD_KMS]
    mov rdx, [rax + KMS_FDEV]
    mov r8, [rdx + FDEV_BAR0]
    test r8, r8
    jz .sw_dis
    movzx ecx, byte [rdi + HEAD_ID]
    mov eax, 1
    shl eax, cl
    not eax
    lock and [rdx + FDEV_VBL_MASK], eax
    mov esi, 4
    shl esi, cl
    not esi
    and [r8 + 0x61002C], esi
    cmp dword [rdx + FDEV_VBL_MASK], 0
    jne .sw_dis
    and dword [r8 + 0x000640], (not 0x04000000)
.sw_dis:
    add rdi, HEAD_VBL_TIMER
    call PLT.hrtimer_try_to_cancel
    kret
kendfunc fermi_vbl_dis

kmod_noexec_stack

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
    mov al, [r14 + CONN_PORT + DP_SOR_IDX]
    mov [rbx + HEAD_ACT_SOR], al
    mov rax, [rbx + HEAD_KMS]
    mov rdi, [rax + KMS_FDEV]
    movzx esi, byte [rbx + HEAD_ID]
    lea rdx, [r14 + CONN_PORT]
    mov rcx, rsp
    call PLT.fermi_evo_modeset
.vbl_on:
    mov rdi, rbx
    call PLT.drm_crtc_vblank_on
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

; void fermi_crtc_flush(crtc, st)
kfunc fermi_crtc_flush
    push rbx
    push r12
    mov rbx, rdi
    mov rdi, [rbx + OFF_CRTC_DEV]
    add rdi, OFF_DRM_EVLOCK
    call PLT._raw_spin_lock_irqsave
    mov r12, rax
    mov rax, [rbx + OFF_CRTC_STATE]
    mov rsi, [rax + OFF_CS_EVENT]
    test rsi, rsi
    jz .unlock
    mov rdi, rbx
    call PLT.drm_crtc_send_vblank_event
    mov rax, [rbx + OFF_CRTC_STATE]
    mov qword [rax + OFF_CS_EVENT], 0
.unlock:
    mov rdi, [rbx + OFF_CRTC_DEV]
    add rdi, OFF_DRM_EVLOCK
    mov rsi, r12
    call PLT._raw_spin_unlock_irqrestore
    pop r12
    pop rbx
    kret
kendfunc fermi_crtc_flush

kfunc fermi_vbl_en
    mov dword [rdi + HEAD_VBL_ON], 1
    add rdi, HEAD_VBL_TIMER
    mov esi, FERMI_VBLANK_NS
    xor edx, edx
    mov ecx, K_HRTIMER_REL
    call PLT.hrtimer_start_range_ns
    xor eax, eax
    kret
kendfunc fermi_vbl_en

kfunc fermi_vbl_dis
    mov dword [rdi + HEAD_VBL_ON], 0
    add rdi, HEAD_VBL_TIMER
    call PLT.hrtimer_try_to_cancel
    kret
kendfunc fermi_vbl_dis

kmod_noexec_stack

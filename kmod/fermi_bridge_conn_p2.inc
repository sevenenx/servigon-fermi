; static int fermi_conn_get_modes(struct drm_connector *c)
klfunc fermi_conn_get_modes
    push rbx
    push r12
    push r13
    mov rbx, rdi                ; cc (CONN_DRM == 0)
    cmp dword [rbx + CONN_PORT + DP_EDID_VALID], 0
    je .fallback
    lea rdi, [rbx + CONN_PORT + DP_EDID]
    mov esi, 128
    call PLT.drm_edid_alloc
    test rax, rax
    jz .fallback
    mov r12, rax
    mov rdi, rbx
    mov rsi, r12
    call PLT.drm_edid_connector_update
    mov rdi, rbx
    call PLT.drm_edid_connector_add_modes
    mov r13d, eax
    mov rdi, r12
    call PLT.drm_edid_free
    test r13d, r13d
    jle .fallback
    mov eax, r13d
    jmp .ret
.fallback:
    mov rdi, rbx
    xor esi, esi
    call PLT.drm_edid_connector_update
    mov rdi, rbx
    mov esi, 1920
    mov edx, 1200
    call PLT.drm_add_modes_noedid
    mov rdi, rbx
    mov esi, 1280
    mov edx, 720
    call PLT.drm_set_preferred_mode
    mov eax, 1
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_conn_get_modes

; static enum drm_connector_status fermi_conn_detect(c, force)
klfunc fermi_conn_detect
    push rbx
    mov rbx, rdi                ; cc
    mov rax, [rbx + CONN_KMS]
    mov rdi, [rax + KMS_FDEV]
    lea rsi, [rbx + CONN_PORT]
    call PLT.fermi_dp_probe_port
    test eax, eax
    jnz .on
    cmp dword [force_dp], 0
    je .off
    cmp byte [rbx + CONN_PORT + DP_PORT_IDX], 0
    je .on
.off:
    mov eax, K_DRM_CONN_OFF
    pop rbx
    kret
.on:
    mov eax, K_DRM_CONN_ON
    pop rbx
    kret
kendfunc fermi_conn_detect

; int fermi_conns_init(struct fermi_kms *kms)
kfunc fermi_conns_init
    push rbx
    push r12
    push r13
    mov rbx, rdi                ; kms
    xor r12d, r12d              ; i = 0..2
.loop:
    imul r13, r12, SZ_CONN_CTX
    lea r13, [rbx + KMS_CONNS + r13] ; cc
    mov [r13 + CONN_KMS], rbx
    lea rdi, [r13 + CONN_PORT]
    mov esi, r12d
    call PLT.fermi_dp_init_port
    lea rdi, [rbx + KMS_DRM]
    lea rsi, [r13 + CONN_DRM]
    lea rdx, [fermi_conn_funcs]
    mov ecx, K_DRM_CONN_DP
    call PLT.drm_connector_init
    test eax, eax
    jnz .ret
    lea rax, [fermi_conn_hfuncs]
    mov [r13 + CONN_DRM + OFF_CONN_HPRIV], rax
    mov byte [r13 + CONN_DRM + OFF_CONN_POLLED], K_DRM_POLL_HPD
    lea rdi, [rbx + KMS_DRM]
    lea rsi, [r13 + CONN_ENC]
    mov edx, K_DRM_ENC_TMDS
    call PLT.drm_simple_encoder_init
    test eax, eax
    jnz .ret
    mov dword [r13 + CONN_ENC + OFF_ENC_PCRTCS], (1 shl FERMI_HEADS) - 1
    lea rdi, [r13 + CONN_DRM]
    lea rsi, [r13 + CONN_ENC]
    call PLT.drm_connector_attach_encoder
    inc r12d
    cmp r12d, FERMI_DP_PORTS
    jb .loop
    xor eax, eax
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_conns_init

; void fermi_hpd_start(struct fermi_kms *kms)
kfunc fermi_hpd_start
    push rbx
    mov rbx, rdi
    mov rdi, [rbx + KMS_FDEV]
    call PLT.fermi_dp_hpd_mask
    mov [rbx + KMS_LAST_HPD], eax
    mov rax, K_WORK_DATA_INIT_VAL
    mov [rbx + KMS_HPD_WORK + OFF_DW_WORK_DATA], rax
    lea rax, [rbx + KMS_HPD_WORK + OFF_DW_WORK_ENT]
    mov [rax], rax
    mov [rax + 8], rax
    lea rax, [fermi_hpd_poll]
    mov [rbx + KMS_HPD_WORK + OFF_DW_WORK_FN], rax
    lea rdi, [rbx + KMS_HPD_WORK + OFF_DW_TIMER]
    lea rsi, [delayed_work_timer_fn]
    mov edx, K_TIMER_IRQSAFE
    xor ecx, ecx
    xor r8d, r8d
    call PLT.timer_init_key
    mov dword [rbx + KMS_HPD_ACTIVE], 1
    mov edi, 500
    call PLT.__msecs_to_jiffies
    mov rcx, rax
    mov edi, K_WORK_CPU_UNBOUND
    mov rsi, [system_unbound_wq]
    lea rdx, [rbx + KMS_HPD_WORK]
    call PLT.queue_delayed_work_on
    pop rbx
    kret
kendfunc fermi_hpd_start

; void fermi_hpd_stop(struct fermi_kms *kms)
kfunc fermi_hpd_stop
    mov dword [rdi + KMS_HPD_ACTIVE], 0
    lea rdi, [rdi + KMS_HPD_WORK]
    call PLT.cancel_delayed_work_sync
    kret
kendfunc fermi_hpd_stop

kmod_noexec_stack

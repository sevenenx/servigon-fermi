section '.text' executable align 16

; int fermi_kms_init(struct fermi_dev *fdev)
kfunc fermi_kms_init
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; fdev
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [fermi_drm_driver]
    mov edx, SZ_FERMI_KMS
    xor ecx, ecx                ; offsetof(fermi_kms, drm) == 0
    call PLT.__devm_drm_dev_alloc
    cmp rax, -4096
    ja .ret
    mov r12, rax                ; kms (= drm)
    mov [r12 + KMS_FDEV], rbx
    mov rdi, r12
    call PLT.drmm_mode_config_init
    test eax, eax
    jnz .ret
    mov dword [r12 + OFF_DRM_MC + OFF_MC_MINW], 64
    mov dword [r12 + OFF_DRM_MC + OFF_MC_MINH], 64
    mov dword [r12 + OFF_DRM_MC + OFF_MC_MAXW], 4096
    mov dword [r12 + OFF_DRM_MC + OFF_MC_MAXH], 4096
    mov dword [r12 + OFF_DRM_MC + OFF_MC_PREFD], 24
    mov dword [r12 + OFF_DRM_MC + OFF_MC_CURW], 64
    mov dword [r12 + OFF_DRM_MC + OFF_MC_CURH], 64
    lea rax, [fermi_mode_funcs]
    mov [r12 + OFF_DRM_MC + OFF_MC_FUNCS], rax
    xor r13d, r13d              ; i = 0..1
.head_loop:
    imul r14, r13, SZ_HEAD_CTX
    lea r14, [r12 + KMS_HEADS + r14]
    mov [r14 + HEAD_ID], r13b
    mov [r14 + HEAD_KMS], r12
    lea rdi, [r14 + HEAD_VBL_TIMER]
    lea rsi, [fermi_vbl_tick]
    mov edx, K_CLOCK_MONO
    mov ecx, K_HRTIMER_REL
    call PLT.hrtimer_setup
    sub rsp, 32                 ; 3 stack args + align (keep 16B!)
    mov qword [rsp], 0          ; modifiers = NULL
    mov qword [rsp + 8], K_DRM_PLANE_PRI
    mov qword [rsp + 16], 0     ; name = NULL
    mov rdi, r12
    lea rsi, [r14 + HEAD_PLANE]
    mov edx, 1
    mov ecx, r13d
    shl edx, cl                 ; BIT(i)
    lea rcx, [fermi_plane_funcs]
    lea r8, [fermi_formats]
    mov r9d, 2
    xor eax, eax                ; variadic
    call PLT.drm_universal_plane_init
    add rsp, 32
    test eax, eax
    jnz .ret
    lea rax, [fermi_plane_hfuncs]
    mov [r14 + HEAD_PLANE + OFF_PLANE_HPRIV], rax
    lea rdi, [r14 + HEAD_PLANE]
    call PLT.drm_plane_enable_fb_damage_clips
    mov rdi, r12
    lea rsi, [r14 + HEAD_CRTC]
    lea rdx, [r14 + HEAD_PLANE]
    xor ecx, ecx
    lea r8, [fermi_crtc_funcs]
    xor r9d, r9d
    xor eax, eax
    call PLT.drm_crtc_init_with_planes
    test eax, eax
    jnz .ret
    lea rax, [fermi_crtc_hfuncs]
    mov [r14 + HEAD_CRTC + OFF_CRTC_HPRIV], rax
    inc r13d
    cmp r13d, FERMI_HEADS
    jb .head_loop
    mov rdi, r12
    call PLT.fermi_conns_init
    test eax, eax
    jnz .ret
    mov rdi, r12
    mov esi, FERMI_HEADS
    call PLT.drm_vblank_init
    test eax, eax
    jnz .ret
    cmp dword [no_evo], 0
    jne .skip_evo
    mov rdi, rbx
    call PLT.fermi_evo_init
.skip_evo:
    mov rdi, r12
    call PLT.drm_mode_config_reset
    mov rdi, r12
    call PLT.drm_kms_helper_poll_init
    mov rdi, r12
    xor esi, esi
    call PLT.drm_dev_register
    test eax, eax
    jnz .ret
    mov rdi, r12
    call PLT.fermi_hpd_start
    mov [rbx + FDEV_KMS], r12
    mov dword [rbx + FDEV_KMS_ACTIVE], 1
    xor eax, eax
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_kms_init

kfunc fermi_kms_resume
    push rbx
    test rdi, rdi
    jz .done
    cmp qword [rdi + FDEV_KMS], 0
    je .done
    mov rbx, rdi
    cmp dword [no_evo], 0
    jne .hpd
    call PLT.fermi_evo_init
.hpd:
    mov rdi, rbx
    call PLT.fermi_dp_hpd_mask
    not eax
    mov rcx, [rbx + FDEV_KMS]
    mov [rcx + KMS_LAST_HPD], eax
    mov rdi, rcx
    call PLT.drm_kms_helper_hotplug_event
.done:
    pop rbx
    kret
kendfunc fermi_kms_resume

kfunc fermi_kms_fini
    push rbx
    push r12
    push r13
    test rdi, rdi
    jz .done
    mov r12, [rdi + FDEV_KMS]
    test r12, r12
    jz .done
    mov rbx, rdi
    mov rdi, r12
    call PLT.fermi_hpd_stop
    mov rdi, r12
    call PLT.drm_kms_helper_poll_fini
    xor r13d, r13d
.stop_vbl:
    imul rax, r13, SZ_HEAD_CTX
    lea rdi, [r12 + KMS_HEADS + rax]
    mov dword [rdi + HEAD_VBL_ON], 0
    add rdi, HEAD_VBL_TIMER
    call PLT.hrtimer_cancel
    inc r13d
    cmp r13d, FERMI_HEADS
    jb .stop_vbl
    mov rdi, r12
    call PLT.drm_atomic_helper_shutdown
    mov rdi, rbx
    call PLT.fermi_evo_fini
    mov rdi, r12
    call PLT.drm_dev_unplug
    mov dword [rbx + FDEV_KMS_ACTIVE], 0
    mov qword [rbx + FDEV_KMS], 0
.done:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_kms_fini

kmod_noexec_stack

; =============================================================================
; fermi_bridge_drm_ioc.inc - Standard /dev/dri/renderD* DRM_RENDER_ALLOW IOCTLs
; =============================================================================

; int fermi_drm_open(struct drm_device *dev, struct drm_file *fp)
kfunc fermi_drm_open
    push rbx
    push r12
    mov r12, [rdi + KMS_FDEV]   ; fdev (KMS_DRM == 0)
    mov rbx, rsi                ; drm_file
    test r12, r12
    jz .enodev
    ; Prevent non-compositor (!CAP_SYS_ADMIN) primary card* opens from hijacking
    ; DRM master while monitors are off (dev->master == NULL -> Mutter EBUSY!).
    mov rax, [rbx + OFF_DFILE_MINOR]
    test rax, rax
    jz .chk_ok
    cmp dword [rax + OFF_DMINOR_TYPE], K_DRM_MINOR_PRI
    jne .chk_ok                 ; /dev/dri/renderD* always allowed
    cmp qword [rdi + OFF_DRM_MASTER], 0
    jne .chk_ok                 ; compositor already holds master -> safe
    mov edi, K_CAP_SYS_ADMIN
    call PLT.capable
    test al, al
    jz .eacces
.chk_ok:
    mov edi, SZ_FILE_CTX
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov [rax + FCTX_FDEV], r12
    mov rcx, [r12 + FDEV_IRQ_CNT]
    mov [rax + FCTX_SEEN_IRQ], rcx
    mov [rbx + OFF_DFILE_PRIV], rax
    lea rdi, [rax + FCTX_LOCK]
    call PLT.mutex_init_generic
    lock inc dword [r12 + FDEV_CLIENTS]
    xor eax, eax
    jmp .ret
.eacces:
    mov eax, -EACCES
    jmp .ret
.enodev:
    mov eax, -ENODEV
    jmp .ret
.enomem:
    mov eax, -ENOMEM
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_drm_open

; void fermi_drm_postclose(struct drm_device *dev, struct drm_file *fp)
kfunc fermi_drm_postclose
    push rbx
    mov rbx, [rsi + OFF_DFILE_PRIV]
    test rbx, rbx
    jz .done
    mov rax, [rbx + FCTX_FDEV]
    test rax, rax
    jz .rel
    lock dec dword [rax + FDEV_CLIENTS]
.rel:
    mov rdi, rbx
    call PLT.fermi_vram_release_ctx
    mov rdi, rbx
    call PLT.fermi_pm_release_ctx
    mov rdi, rbx
    call PLT.fermi_dma_release_all
    mov rdi, rbx
    call PLT.kfree
.done:
    pop rbx
    kret
kendfunc fermi_drm_postclose

; DRM ioctl adapters: (rdi=drm_dev, rsi=kdata, rdx=drm_file) -> eax
klfunc fermi_drm_pm
    mov rcx, [rdx + OFF_DFILE_PRIV]
    mov rdx, [rdi + KMS_FDEV]
    mov rdi, rsi
    call PLT.fermi_pm_exec
    kret
kendfunc fermi_drm_pm

klfunc fermi_drm_submit
    mov rdx, [rdx + OFF_DFILE_PRIV]
    mov rdi, rsi
    call PLT.fermi_submit_exec
    kret
kendfunc fermi_drm_submit

klfunc fermi_drm_userptr
    mov rdx, [rdx + OFF_DFILE_PRIV]
    mov rdi, rsi
    call PLT.fermi_userptr_exec
    kret
kendfunc fermi_drm_userptr

klfunc fermi_drm_fence
    mov rdx, [rdi + KMS_FDEV]
    mov rdi, rsi
    call fermi_fence_exec
    kret
kendfunc fermi_drm_fence

klfunc fermi_drm_valloc
    mov rdx, [rdx + OFF_DFILE_PRIV]
    mov rdi, rsi
    call PLT.fermi_vram_alloc_exec
    kret
kendfunc fermi_drm_valloc

klfunc fermi_drm_vfree
    mov rdx, [rdx + OFF_DFILE_PRIV]
    mov rdi, rsi
    call PLT.fermi_vram_free_exec
    kret
kendfunc fermi_drm_vfree

klfunc fermi_drm_stat
    mov rdx, [rdi + KMS_FDEV]
    mov rdi, rsi
    call fermi_gpu_stat_fill
    kret
kendfunc fermi_drm_stat

klfunc fermi_drm_telem
    mov rdx, [rdi + KMS_FDEV]
    mov rdi, rsi
    call PLT.fermi_telem_v1_fill
    kret
kendfunc fermi_drm_telem

section '.rodata' align 8
klobj s_dioc_pm
    db 'FERMI_PM_CTL', 0
kendobj s_dioc_pm
klobj s_dioc_sub
    db 'FERMI_SUBMIT', 0
kendobj s_dioc_sub
klobj s_dioc_uptr
    db 'FERMI_USERPTR_DMA', 0
kendobj s_dioc_uptr
klobj s_dioc_fenc
    db 'FERMI_FENCE_WAIT', 0
kendobj s_dioc_fenc
klobj s_dioc_valc
    db 'FERMI_VRAM_ALLOC', 0
kendobj s_dioc_valc
klobj s_dioc_vfre
    db 'FERMI_VRAM_FREE', 0
kendobj s_dioc_vfre
klobj s_dioc_stat
    db 'FERMI_GPU_STAT', 0
kendobj s_dioc_stat
klobj s_dioc_tel
    db 'FERMI_TELEM_V1', 0
kendobj s_dioc_tel

align 8
kobj fermi_drm_ioctls
    ; 0: DRM_IOCTL_FERMI_PM_CTL (0x40)
    dd DRM_IOC_FERMI_PM_CTL, K_DRM_RENDER_ALLOW
    dq fermi_drm_pm, s_dioc_pm
    ; 1: DRM_IOCTL_FERMI_SUBMIT (0x41)
    dd DRM_IOC_FERMI_SUBMIT, K_DRM_RENDER_ALLOW
    dq fermi_drm_submit, s_dioc_sub
    ; 2: DRM_IOCTL_FERMI_USERPTR_DMA (0x42)
    dd DRM_IOC_FERMI_USERPTR, K_DRM_RENDER_ALLOW
    dq fermi_drm_userptr, s_dioc_uptr
    ; 3: DRM_IOCTL_FERMI_FENCE_WAIT (0x43)
    dd DRM_IOC_FERMI_FENCE, K_DRM_RENDER_ALLOW
    dq fermi_drm_fence, s_dioc_fenc
    ; 4: DRM_IOCTL_FERMI_VRAM_ALLOC (0x44)
    dd DRM_IOC_FERMI_VALLOC, K_DRM_RENDER_ALLOW
    dq fermi_drm_valloc, s_dioc_valc
    ; 5: DRM_IOCTL_FERMI_VRAM_FREE (0x45)
    dd DRM_IOC_FERMI_VFREE, K_DRM_RENDER_ALLOW
    dq fermi_drm_vfree, s_dioc_vfre
    ; 6: DRM_IOCTL_FERMI_GPU_STAT (0x46)
    dd DRM_IOC_FERMI_STAT, K_DRM_RENDER_ALLOW
    dq fermi_drm_stat, s_dioc_stat
    ; 7: DRM_IOCTL_FERMI_TELEM_V1 (0x47)
    dd DRM_IOC_FERMI_TELEM, K_DRM_RENDER_ALLOW
    dq fermi_drm_telem, s_dioc_tel
kendobj fermi_drm_ioctls
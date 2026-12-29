; =============================================================================
; libfermi_ring0_p3.inc - Direct Ring-0 Userptr DMA & PowerMizer C API (v6.0)
; =============================================================================

; int fermi_v60_userptr_dma(ctx, user_ptr, vram_va, size, dir, gpu_ns_out)
pfunc fermi_v60_userptr_dma
    push rbx
    sub rsp, 56
    test rdi, rdi
    jz .einval
    cmp dword [rdi + OFF_FC_R0], 0
    je .enodev
    mov rbx, r9
    mov [rsp + 0], rsi
    mov [rsp + 8], rdx
    mov [rsp + 16], rcx
    mov [rsp + 24], r8d
    mov dword [rsp + 28], 0
    mov qword [rsp + 32], 0
    mov esi, R0_IOC_USERPTR_DMA
    mov edx, R0_DRM_USERPTR_DMA
    mov rcx, rsp
    call r0_ioctl_cmd
    test eax, eax
    jnz .ret
    test rbx, rbx
    jz .ret
    mov rcx, [rsp + 32]
    mov [rbx], rcx
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret: add rsp, 56
    pop rbx
    pret
pendfunc fermi_v60_userptr_dma

; int fermi_v60_pm_ctl(ctx, cmd, mhz_out, therm_out)
pfunc fermi_v60_pm_ctl
    push rbx
    push r12
    sub rsp, 32
    test rdi, rdi
    jz .einval
    cmp dword [rdi + OFF_FC_R0], 0
    je .enodev
    mov rbx, rdx
    mov r12, rcx
    mov [rsp + 0], esi
    mov dword [rsp + 4], 0
    mov esi, R0_IOC_PM_CTL
    mov edx, R0_DRM_PM_CTL
    mov rcx, rsp
    call r0_ioctl_cmd
    test eax, eax
    jnz .ret
    test rbx, rbx
    jz .th
    mov ecx, [rsp + 8]
    mov [rbx], ecx
.th: test r12, r12
    jz .ret
    mov ecx, [rsp + 12]
    mov [r12], ecx
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret: add rsp, 32
    pop r12
    pop rbx
    pret
pendfunc fermi_v60_pm_ctl
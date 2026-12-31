; =============================================================================
; fermi_bridge_userptr_p2.inc - Pin/Map, DMA Dispatch & Userptr IOCTL (v6.1)
; =============================================================================
    mov rdi, r13
    and rdi, -4096
    mov esi, r15d
    xor edx, edx
    cmp dword [r12 + UUPTR_DIR], 0
    je .do_pin
    mov edx, K_FOLL_WRITE
.do_pin:
    mov rcx, [rbx + FDEV_UPTR_PAGES]
    call PLT.pin_user_pages_fast
    test eax, eax
    jle .pin_err
    mov [rsp + 32], eax
    cmp eax, r15d
    jne .pin_short
    mov dword [rsp + 40], 0
.map_lp:
    mov r13d, [rsp + 40]
    cmp r13d, r15d
    jae .run_dma
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rax, [rbx + FDEV_UPTR_PAGES]
    mov rsi, [rax + r13*8]
    xor edx, edx
    mov ecx, 4096
    mov r8d, [rsp + 24]
    xor r9d, r9d
    call PLT.dma_map_page_attrs
    cmp rax, K_DMA_ERR_VAL
    je .map_err
    mov rcx, rax
    shr rcx, 40
    test rcx, rcx
    jnz .map_err_cur
    mov rcx, [rbx + FDEV_UPTR_DMAS]
    mov [rcx + r13*8], rax
    inc dword [rsp + 40]
    jmp .map_lp
.run_dma:
    mov r8, [rbx + FDEV_BAR1]
    mov r9, [rbx + FDEV_BAR0]
    mov rdx, [rbx + FDEV_UPTR_DMAS]
    mov ecx, r15d
    call fermi_uptr_write_gtt_ptes
    mov rdi, rbx
    lea rsi, [r14 + FERMI_UPTR_GTT_BASE]
    mov rdx, [rsp + 16]
    cmp dword [r12 + UUPTR_DIR], 0
    je .fire
    xchg rsi, rdx
.fire:
    mov ecx, [rsp + 48]
    call PLT.fermi_pfifo_run_m2mf
    mov r14, rax
    mov r8, [rbx + FDEV_BAR1]
    mov r9, [rbx + FDEV_BAR0]
    xor edx, edx
    mov ecx, r15d
    call fermi_uptr_write_gtt_ptes
    jmp .cleanup
.map_err_cur:
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rsi, rax
    mov edx, 4096
    mov ecx, [rsp + 24]
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
.map_err:
    mov r14, -ENOMEM
    jmp .cleanup
.pin_short:
    mov dword [rsp + 40], 0
    mov r14, -EFAULT
.cleanup:
    mov esi, [rsp + 40]
    mov edx, [rsp + 32]
    mov ecx, [rsp + 24]
    call uptr_unmap_unpin
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    test r14, r14
    js .ret_r14
    add [r12 + UUPTR_GPU_NS], r14
    mov rax, [rsp + 48]
    add [rsp + 8], rax
    add [rsp + 16], rax
    sub [rsp + 0], rax
    jmp .chunk_lp
.claim_err:
    movsxd r14, eax
    jmp .pin_unlk
.pin_err:
    movsxd r14, eax
    test r14, r14
    jnz .pin_unlk
    mov r14, -EFAULT
.pin_unlk:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.ret_r14:
    mov eax, r14d
    jmp .ret
.ok:
    lock inc qword [rbx + FDEV_DMAS]
    mov rax, [r12 + UUPTR_SIZE]
    lock add [rbx + FDEV_DMA_BYTES], rax
    mov rax, [r12 + UUPTR_GPU_NS]
    lock add [rbx + FDEV_GPU_NS], rax
    xor eax, eax
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret: add rsp, 64
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_userptr_exec

; static void uptr_unmap_unpin(rbx=fdev, esi=mapped, edx=pinned, ecx=dma_dir)
klfunc uptr_unmap_unpin
    push r12
    push r13
    push r14
    push r15
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    xor r15d, r15d
.lp: cmp r15d, r12d
    jae .unpin
    mov rdi, [rbx + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov rax, [rbx + FDEV_UPTR_DMAS]
    mov rsi, [rax + r15*8]
    mov edx, 4096
    mov ecx, r14d
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
    inc r15d
    jmp .lp
.unpin: test r13d, r13d
    jle .done
    mov rdi, [rbx + FDEV_UPTR_PAGES]
    mov esi, r13d
    call PLT.unpin_user_pages
.done: pop r15
    pop r14
    pop r13
    pop r12
    kret
kendfunc uptr_unmap_unpin

; long fermi_ioctl_userptr(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_userptr
    push rbx
    push r12
    sub rsp, 48
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_USERPTR
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_userptr_exec
    test eax, eax
    js .err
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_USERPTR
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    xor eax, eax
    jmp .ret
.err:
    movsxd rax, eax
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 48
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_userptr
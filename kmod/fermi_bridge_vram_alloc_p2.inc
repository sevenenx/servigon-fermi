; =============================================================================
; fermi_bridge_vram_alloc_p2.inc - VRAM Free, Reclamation & IOCTLs (v6.0)
; =============================================================================

; int fermi_vram_free_exec(rdi=kreq, rdx=ctx)
kfunc fermi_vram_free_exec
    push rbx
    push r12
    push r13
    mov r13, [rdi + UVFREE_GPU_VA]
    mov r12, rdx
    mov rbx, [r12 + FCTX_FDEV]
    test rbx, rbx
    jz .enodev
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov r8, [rbx + FDEV_VRAM_SLOTS]
    test r8, r8
    jz .unlk_enoent
    xor ecx, ecx
.scan:
    cmp ecx, FERMI_VRAM_SLOTS_MAX
    jae .unlk_enoent
    imul rax, rcx, SZ_VRAM_SLOT
    cmp [r8 + rax + VSLOT_OWNER], r12
    jne .nxt
    cmp [r8 + rax + VSLOT_VA], r13
    jne .nxt
    mov rdx, [r8 + rax + VSLOT_SIZE]
    mov qword [r8 + rax + VSLOT_OWNER], 0
    mov qword [r8 + rax + VSLOT_VA], 0
    mov qword [r8 + rax + VSLOT_SIZE], 0
    cmp [rbx + FDEV_VRAM_USED], rdx
    jb .zero_used
    sub [rbx + FDEV_VRAM_USED], rdx
    jmp .ok_unlk
.zero_used:
    mov qword [rbx + FDEV_VRAM_USED], 0
.ok_unlk:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    jmp .ret
.nxt:
    inc ecx
    jmp .scan
.unlk_enoent:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, -ENOENT
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_free_exec

; void fermi_vram_release_ctx(struct fermi_file_ctx *ctx)
kfunc fermi_vram_release_ctx
    push rbx
    push r12
    mov r12, rdi
    test r12, r12
    jz .done
    mov rbx, [r12 + FCTX_FDEV]
    test rbx, rbx
    jz .done
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    cmp [rbx + FDEV_COMPUTE_OWNER], r12
    jne .rel_slots
    mov rsi, [rbx + FDEV_FENCE_SEQ]
    cmp rsi, [rbx + FDEV_COMP_SEQ]
    jbe .clr_owner
    mov rdi, rbx
    mov edx, 2000
    call PLT.fermi_fence_wait_seq
    test eax, eax
    jns .clr_owner
    mov rax, [rbx + FDEV_FENCE_SEQ]
    mov [rbx + FDEV_COMP_SEQ], rax
.clr_owner:
    mov qword [rbx + FDEV_COMPUTE_OWNER], 0
.rel_slots:
    mov r8, [rbx + FDEV_VRAM_SLOTS]
    test r8, r8
    jz .unlk
    xor ecx, ecx
.scan:
    cmp ecx, FERMI_VRAM_SLOTS_MAX
    jae .unlk
    imul rax, rcx, SZ_VRAM_SLOT
    cmp [r8 + rax + VSLOT_OWNER], r12
    jne .nxt
    mov rdx, [r8 + rax + VSLOT_SIZE]
    mov qword [r8 + rax + VSLOT_OWNER], 0
    mov qword [r8 + rax + VSLOT_VA], 0
    mov qword [r8 + rax + VSLOT_SIZE], 0
    cmp [rbx + FDEV_VRAM_USED], rdx
    jb .zused
    sub [rbx + FDEV_VRAM_USED], rdx
    jmp .nxt
.zused:
    mov qword [rbx + FDEV_VRAM_USED], 0
.nxt:
    inc ecx
    jmp .scan
.unlk:
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_release_ctx

; long fermi_ioctl_vram_alloc(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_vram_alloc
    push rbx
    push r12
    sub rsp, 32
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_VALLOC
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_vram_alloc_exec
    test eax, eax
    js .err
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_VALLOC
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
    add rsp, 32
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_vram_alloc

; long fermi_ioctl_vram_free(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_vram_free
    push rbx
    sub rsp, 24
    mov rbx, rdi
    mov rdi, rsp
    mov edx, SZ_UAPI_VFREE
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_vram_free_exec
    movsxd rax, eax
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 24
    pop rbx
    kret
kendfunc fermi_ioctl_vram_free
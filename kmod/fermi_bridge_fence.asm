; fermi_bridge_fence.asm - Ring-0 Fence Wait, GPU Stat & DRM Render Node IOCTLs
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'
extrn __kmalloc_noprof
extrn kfree
extrn mutex_init_generic
extrn mutex_lock
extrn mutex_unlock
extrn capable
extrn _copy_from_user
extrn _copy_to_user
extrn fermi_fence_wait_seq
extrn fermi_pm_read_therm
extrn fermi_pm_exec
extrn fermi_pm_release_ctx
extrn fermi_telem_v1_fill
extrn fermi_submit_exec
extrn fermi_userptr_exec
extrn fermi_vram_alloc_exec
extrn fermi_vram_free_exec
extrn fermi_vram_release_ctx
extrn fermi_dma_release_all

section '.text' executable align 16

; int fermi_fence_exec(rdi=kreq, rdx=fdev)
kfunc fermi_fence_exec
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12, rdi
    mov rbx, rdx
    test rbx, rbx
    jz .enodev
    mov r13, [r12 + UFENCE_SEQ]
    test r13, r13
    jnz .have_seq
    mov r13, [rbx + FDEV_FENCE_SEQ]
    test r13, r13
    jz .done0
.have_seq:
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jbe .done0
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    xor eax, eax
    cmp r13, [rbx + FDEV_COMP_SEQ]
    jbe .unlk_done
    mov rdi, rbx
    mov esi, r13d
    mov edx, [r12 + UFENCE_TMO_MS]
    call PLT.fermi_fence_wait_seq
.unlk_done:
    mov r13d, eax
    mov [r12 + UFENCE_STATUS], eax
    mov rdx, [rbx + FDEV_COMP_SEQ]
    mov [r12 + UFENCE_COMP_SEQ], rdx
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, r13d
    jmp .ret
.done0:
    mov dword [r12 + UFENCE_STATUS], 0
    mov rcx, [rbx + FDEV_COMP_SEQ]
    mov [r12 + UFENCE_COMP_SEQ], rcx
    xor eax, eax
    jmp .ret
.enodev: mov eax, -ENODEV
.ret: add rsp, 8
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_fence_exec

; long fermi_ioctl_fence_wait(struct fermi_file_ctx *ctx, void __user *arg)
kfunc fermi_ioctl_fence_wait
    push rbx
    push r12
    sub rsp, 32
    mov rbx, [rdi + FCTX_FDEV]
    mov r12, rsi
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_FENCE
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rdi, rsp
    mov rdx, rbx
    call fermi_fence_exec
    mov ebx, eax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_FENCE
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    movsxd rax, ebx
    jmp .ret
.efault: mov rax, -EFAULT
.ret: add rsp, 32
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_fence_wait

; int fermi_gpu_stat_fill(rdi=kst, rdx=fdev)
kfunc fermi_gpu_stat_fill
    push rbx
    push r12
    mov r12, rdi
    mov rbx, rdx
    test rbx, rbx
    jz .enodev
    xor eax, eax
    mov ecx, SZ_UAPI_GPU_STAT / 8
    rep stosq
    mov dword [r12 + USTAT_ABI_VER], 0x0600
    mov eax, [rbx + FDEV_PM_MHZ]
    test eax, eax
    jnz .mhz_ok
    mov eax, 540
.mhz_ok: mov [r12 + USTAT_MHZ], eax
    mov rdi, rbx
    call PLT.fermi_pm_read_therm
    mov [r12 + USTAT_THERM], eax
    mov eax, [rbx + FDEV_PM_MODE]
    mov [r12 + USTAT_PM_MODE], eax
    mov eax, [rbx + FDEV_CLIENTS]
    mov [r12 + USTAT_CLIENTS], eax
    mov eax, [rbx + FDEV_RESET_CNT]
    mov [r12 + USTAT_RESETS], eax
    xor eax, eax
    cmp dword [rbx + FDEV_MSI_EN], 0
    setne al
    cmp dword [rbx + FDEV_IRQ_ARMED], 0
    jz .c2
    or eax, 2
.c2: cmp dword [rbx + FDEV_KMS_ACTIVE], 0
    jz .c3
    or eax, 4
.c3: or eax, FERMI_CAP_V60_ALL
    mov [r12 + USTAT_CAPS], eax
    mov eax, [rbx + FDEV_IRQ_NUM]
    mov [r12 + USTAT_IRQ_NUM], eax
    mov rax, [rbx + FDEV_VRAM_USED]
    mov [r12 + USTAT_VRAM_USED], rax
    mov qword [r12 + USTAT_VRAM_TOTAL], FERMI_VRAM_HEAP_SIZE
    mov rax, [rbx + FDEV_GTT_USED]
    mov [r12 + USTAT_GTT_USED], rax
    mov qword [r12 + USTAT_GTT_TOTAL], FERMI_BRIDGE_MAX_GTT
    mov rax, [rbx + FDEV_LAUNCHES]
    mov [r12 + USTAT_LAUNCHES], rax
    mov rax, [rbx + FDEV_DMAS]
    mov [r12 + USTAT_DMAS], rax
    mov rax, [rbx + FDEV_GPU_NS]
    mov [r12 + USTAT_GPU_NS], rax
    mov rax, [rbx + FDEV_IRQ_CNT]
    mov [r12 + USTAT_IRQ_CNT], rax
    xor eax, eax
    jmp .ret
.enodev: mov eax, -ENODEV
.ret: pop r12
    pop rbx
    kret
kendfunc fermi_gpu_stat_fill

; long fermi_ioctl_gpu_stat(struct fermi_dev *fdev, void __user *arg)
kfunc fermi_ioctl_gpu_stat
    push r12
    sub rsp, 104
    mov rdx, rdi
    mov r12, rsi
    mov rdi, rsp
    call fermi_gpu_stat_fill
    test eax, eax
    js .err
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_GPU_STAT
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    xor eax, eax
    jmp .ret
.err: movsxd rax, eax
    jmp .ret
.efault: mov rax, -EFAULT
.ret: add rsp, 104
    pop r12
    kret
kendfunc fermi_ioctl_gpu_stat
include 'fermi_bridge_drm_ioc.inc'
kmod_noexec_stack
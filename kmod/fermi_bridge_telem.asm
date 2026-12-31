; =============================================================================
; fermi_bridge_telem.asm - Ring-0 Versioned TELEM V1 IOCTL & Runtime-PM Wiring
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn _copy_to_user
extrn fermi_pm_read_therm
extrn pm_runtime_set_autosuspend_delay
extrn __pm_runtime_use_autosuspend

section '.text' executable align 16

; int fermi_telem_v1_fill(rdi=ktel, rdx=fdev)
kfunc fermi_telem_v1_fill
    push rbx
    push r12
    mov r12, rdi
    mov rbx, rdx
    test rbx, rbx
    jz .enodev
    xor eax, eax
    mov ecx, SZ_UAPI_TELEM_V1 / 8
    rep stosq
    mov dword [r12 + UTEL_SIZE], SZ_UAPI_TELEM_V1
    mov dword [r12 + UTEL_ABI_VER], FERMI_BRIDGE_ABI_VER
    mov rdi, rbx
    call PLT.fermi_pm_read_therm
    mov [r12 + UTEL_THERM], eax
    mov eax, [rbx + FDEV_PM_MHZ]
    test eax, eax
    jnz .mhz_ok
    mov eax, 540
.mhz_ok:
    mov [r12 + UTEL_MHZ], eax
    mov eax, [rbx + FDEV_PM_MODE]
    mov [r12 + UTEL_PM_STATE], eax
    mov eax, [rbx + FDEV_CLIENTS]
    mov [r12 + UTEL_CLIENTS], eax
    mov eax, [rbx + FDEV_THERM_CAP]
    test eax, eax
    jnz .tc_ok
    mov eax, 75
.tc_ok:
    mov [r12 + UTEL_THERM_CAP], eax
    mov eax, [rbx + FDEV_RESET_CNT]
    mov [r12 + UTEL_RESETS], eax
    mov eax, [rbx + FDEV_THROTTLE_CNT]
    mov [r12 + UTEL_THROTTLES], eax
    mov eax, [rbx + FDEV_BOOST_REFS]
    mov [r12 + UTEL_BOOST_REFS], eax
    mov rax, [rbx + FDEV_LAUNCHES]
    mov [r12 + UTEL_LAUNCHES], rax
    mov rax, [rbx + FDEV_GPU_NS]
    mov [r12 + UTEL_GPU_BUSY_NS], rax
    mov rax, [rbx + FDEV_DMA_BYTES]
    mov [r12 + UTEL_DMA_BYTES], rax
    mov rax, [rbx + FDEV_VRAM_USED]
    mov [r12 + UTEL_VRAM_USED], rax
    mov qword [r12 + UTEL_VRAM_TOTAL], FERMI_VRAM_HEAP_SIZE
    mov rax, [rbx + FDEV_VBL_CNT]
    mov [r12 + UTEL_VBL_CNT], rax
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r12
    pop rbx
    kret
kendfunc fermi_telem_v1_fill

; long fermi_ioctl_telem_v1(struct fermi_dev *fdev, void __user *arg)
kfunc fermi_ioctl_telem_v1
    push rbx
    push r12
    sub rsp, 96                 ; [rsp]=fermi_telem_v1(88B)
    mov rbx, rdi
    mov r12, rsi
    mov rdi, rsp
    mov rdx, rbx
    call fermi_telem_v1_fill
    test eax, eax
    js .err
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_TELEM_V1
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
    add rsp, 96
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_telem_v1

; void fermi_rpm_probe_init(struct pci_dev *pdev)
; PCI core already enables runtime PM before probe() -> never call pm_runtime_enable() again!
kfunc fermi_rpm_probe_init
    push rbx
    sub rsp, 8
    lea rbx, [rdi + OFF_PCI_DEV_DEV]
    mov rdi, rbx
    mov esi, 5000               ; 5 s autosuspend delay (only when 0 clients & all DP OFF)
    call PLT.pm_runtime_set_autosuspend_delay
    mov rdi, rbx
    mov esi, 1
    call PLT.__pm_runtime_use_autosuspend
    add rsp, 8
    pop rbx
    kret
kendfunc fermi_rpm_probe_init

; void fermi_rpm_remove_fini(struct pci_dev *pdev)
kfunc fermi_rpm_remove_fini
    lea rdi, [rdi + OFF_PCI_DEV_DEV]
    xor esi, esi
    call PLT.__pm_runtime_use_autosuspend
    kret
kendfunc fermi_rpm_remove_fini

kmod_noexec_stack

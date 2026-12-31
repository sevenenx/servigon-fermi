; =============================================================================
; fermi_bridge_pramin.asm - Pure FASM2 Ring-0 Mutex-Locked PRAMIN IOCTL
; Serializes ALL Ring-3 PRAMIN (0x001700/0x700000) ops under FDEV_DISP_LOCK
; (the exact mutex held by 60 Hz KMS fermi_evo_upload_fb) & enforces strict
; vram_addr + size <= FERMI_DISP_VRAM_BASE (0x20000000) hardware isolation!
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn mutex_lock
extrn mutex_unlock
extrn _copy_from_user
extrn _copy_to_user
extrn fermi_vram_rd32
extrn fermi_vram_wr32
extrn fermi_vram_zero
extrn fermi_vram_flush
extrn capable

section '.text' executable align 16

; long fermi_ioctl_pramin(struct fermi_dev *fdev, void __user *arg)
; Stack: 3 callee pushes (24B) + sub rsp, 40 = 64B (16B aligned!)
; [rsp+0..23] = struct fermi_pramin_op (24B)
kfunc fermi_ioctl_pramin
    push rbx
    push r12
    push r13
    sub rsp, 40
    mov rbx, rdi                ; fdev
    mov r12, rsi                ; user_arg
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR0], 0
    je .enodev
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_PRAMIN
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov r13, [rsp + UPRAM_ADDR] ; vram_addr
    test r13, 3                 ; must be 4-byte aligned
    jnz .einval
    mov eax, [rsp + UPRAM_OP]
    cmp eax, 3
    ja .einval
    test eax, eax               ; op==0 (RD32 read-only) allowed; WR32/WR64/ZERO_4K root-only!
    jz .op_ok
    mov edi, 21                 ; CAP_SYS_ADMIN
    call PLT.capable
    test al, al
    jz .eperm
    mov eax, [rsp + UPRAM_OP]
.op_ok:
    mov edx, 4
    cmp eax, 2
    jne .chk_z
    mov edx, 8
    jmp .chk_lim
.chk_z:
    cmp eax, 3
    jne .chk_lim
    test r13, 0xFFF             ; ZERO_4K must be 4 KiB aligned
    jnz .einval
    mov edx, 4096
.chk_lim:
    lea rcx, [r13 + rdx]
    cmp rcx, r13
    jb .einval
    cmp rcx, FERMI_DISP_VRAM_BASE ; NEVER allow Ring-3 into display scanout VRAM!
    ja .einval
    ; Acquire the exact kernel mutex that protects 60 Hz KMS 0x1700 PRAMIN!
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    mov eax, [rsp + UPRAM_OP]
    test eax, eax
    jz .do_rd32
    cmp eax, 1
    je .do_wr32
    cmp eax, 2
    je .do_wr64
    ; op == 3: ZERO_4K
    mov rdi, rbx
    mov rsi, r13
    mov edx, 4096
    call PLT.fermi_vram_zero
    jmp .chk_fl
.do_rd32:
    mov rdi, rbx
    mov rsi, r13
    call PLT.fermi_vram_rd32
    mov eax, eax
    mov [rsp + UPRAM_VAL64], rax
    jmp .unlock
.do_wr32:
    mov rdi, rbx
    mov rsi, r13
    mov edx, [rsp + UPRAM_VAL64]
    call PLT.fermi_vram_wr32
    jmp .chk_fl
.do_wr64:
    mov rdi, rbx
    mov rsi, r13
    mov edx, [rsp + UPRAM_VAL64]
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    lea rsi, [r13 + 4]
    mov rdx, [rsp + UPRAM_VAL64]
    shr rdx, 32
    call PLT.fermi_vram_wr32
.chk_fl:
    test dword [rsp + UPRAM_FLAGS], 1
    jz .unlock
    mov rdi, rbx
    call PLT.fermi_vram_flush
.unlock:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    cmp dword [rsp + UPRAM_OP], 0
    jne .ok
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_PRAMIN
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
.ok:
    xor eax, eax
    jmp .ret
.eperm:
    mov rax, -EPERM
    jmp .ret
.enodev:
    mov rax, -ENODEV
    jmp .ret
.efault:
    mov rax, -EFAULT
    jmp .ret
.einval:
    mov rax, -EINVAL
.ret:
    add rsp, 40
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_pramin

kmod_noexec_stack

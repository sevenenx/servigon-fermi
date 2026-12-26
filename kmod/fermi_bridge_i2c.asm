; =============================================================================
; fermi_bridge_i2c.asm - Pure FASM2 Ring-0 Hybrid-Pad I2C DDC EDID & DP Probe
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn fermi_dp_pad_mode
extrn fermi_dp_aux_xfer
extrn __udelay
extrn usleep_range_state
extrn mutex_lock
extrn mutex_unlock

section '.rodata' align 8
klobj k_edid_hdr
    db 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00
kendobj k_edid_hdr

section '.text' executable align 16

; static void i2c_set(d, reg, *st, bit, val)
klfunc i2c_set
    mov eax, [rdx]
    test r8d, r8d
    jz .clr
    or eax, ecx
    jmp .wr
.clr:
    not ecx
    and eax, ecx
.wr:
    mov [rdx], eax
    mov r9, [rdi + FDEV_BAR0]
    mov [r9 + rsi], eax
    mov eax, [r9 + rsi]
    mov edi, 10
    call PLT.__udelay
    kret
kendfunc i2c_set

; static int i2c_wr(d, reg, *st, byte b)
klfunc i2c_wr
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12d, esi
    mov r13, rdx
    movzx r14d, cl
    mov r15d, 7
.bit_loop:
    mov r8d, r14d
    mov ecx, r15d
    shr r8d, cl
    and r8d, 1
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 2
    call i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    dec r15d
    jns .bit_loop
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 2
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + r12]
    test eax, 2
    sete r14b
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    movzx eax, r14b
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc i2c_wr

; int fermi_dp_i2c_edid(d, ch, reg, edid[128])
kfunc fermi_dp_i2c_edid
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    mov rbx, rdi                ; d
    movzx r12d, sil             ; ch
    mov r13d, edx               ; reg
    mov r14, rcx                ; edid
    mov dword [rsp], 7          ; st = 7
    mov esi, r12d
    mov edx, 1
    call PLT.fermi_dp_pad_mode
    mov edi, 2000
    mov esi, 3000
    mov edx, K_TASK_UNINT
    call PLT.usleep_range_state
    mov rax, [rbx + FDEV_BAR0]
    mov dword [rax + r13], 7
    mov edi, 500
    call PLT.__udelay
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + r13]
    and eax, 3
    cmp eax, 3
    je .bus_ok
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call PLT.fermi_dp_pad_mode
    mov eax, -ENXIO
    jmp .ret

include 'fermi_bridge_i2c_p2.inc'

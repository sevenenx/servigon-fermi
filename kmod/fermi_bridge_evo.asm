; =============================================================================
; fermi_bridge_evo.asm - Pure FASM2 Ring-0 NV_PDISP EVO 0x857D Init & VPLL
; Pure PRAMIN, ZERO BAR3 / ZERO GPU-MMU TLB, NEVER touches SOR0/DAC0.
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

EVO_DMA_HANDLE = 0x00000001

extrn fermi_vram_probe
extrn fermi_vram_zero
extrn fermi_vram_wr32
extrn fermi_vram_copy_in
extrn fermi_vram_flush
extrn fermi_dp_train_link
extrn fermi_dp_setup_sor
extrn fermi_dp_sor_power
extrn mutex_lock
extrn mutex_unlock
extrn usleep_range_state
extrn _dev_warn

section '.rodata' align 8
klobj str_evo_tmo
    db 'fermi_bridge: EVO Core init timeout (0x%08x)', 10, 0
kendobj str_evo_tmo
klobj str_evo_err
    db 'fermi_bridge: EVO err mthd=0x%04x type=%u data=0x%08x', 10, 0
kendobj str_evo_err

section '.text' executable align 16

; int fermi_evo_init(struct fermi_dev *d)
kfunc fermi_evo_init
    push rbx
    push r12
    push r13
    test rdi, rdi
    jz .enodev
    cmp qword [rdi + FDEV_BAR0], 0
    je .enodev
    mov rbx, rdi
    call PLT.fermi_vram_probe
    test eax, eax
    jnz .eio
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    mov r12, FERMI_DISP_VRAM_BASE + FERMI_DISP_INST_OFF
    mov rdi, rbx
    mov rsi, r12
    mov edx, 0x2000
    call PLT.fermi_vram_zero
    mov rdi, rbx
    mov rsi, FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF
    mov edx, 0x1000
    call PLT.fermi_vram_zero
    mov rdi, rbx
    lea rsi, [r12 + 0x1000]
    mov edx, 0x0019003D
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    lea rsi, [r12 + 0x1004]
    mov edx, 0x3FFFFFFF
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    lea rsi, [r12 + 0x1014]
    mov edx, 0x00020000
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    lea rsi, [r12 + 0x0008]
    mov edx, EVO_DMA_HANDLE
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    lea rsi, [r12 + 0x000C]
    mov edx, 0x00400000
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    call PLT.fermi_vram_flush
    mov r13, [rbx + FDEV_BAR0]
    mov eax, [r13 + 0x614004]
    mov [r13 + 0x610184], eax
    xor ecx, ecx
.cp_head:
    mov eax, ecx
    shl eax, 11
    mov edx, ecx
    shl edx, 4
    mov r8d, [r13 + rax + 0x616100]
    mov [r13 + rdx + 0x610190], r8d
    mov r8d, [r13 + rax + 0x616104]
    mov [r13 + rdx + 0x610194], r8d
    mov r8d, [r13 + rax + 0x616108]
    mov [r13 + rdx + 0x610198], r8d
    mov r8d, [r13 + rax + 0x61610C]
    mov [r13 + rdx + 0x61019C], r8d
    inc ecx
    cmp ecx, FERMI_HEADS
    jb .cp_head
    xor ecx, ecx
.cp_dac:
    mov eax, ecx
    shl eax, 11
    mov r8d, [r13 + rax + 0x61A000]
    mov [r13 + rcx*4 + 0x6101D0], r8d
    mov r8d, [r13 + rax + 0x61E000]
    mov [r13 + rcx*4 + 0x6101F0], r8d
    inc ecx
    cmp ecx, 3
    jb .cp_dac
    xor ecx, ecx
.cp_sor:
    mov eax, ecx
    shl eax, 11
    mov r8d, [r13 + rax + 0x61C000]
    mov [r13 + rcx*4 + 0x6101E0], r8d
    inc ecx
    cmp ecx, 4
    jb .cp_sor
    test dword [r13 + 0x610024], 0x100
    jz .evo_core
    mov dword [r13 + 0x610024], 0x100
    and dword [r13 + 0x6194E8], not 1
    mov r12d, 2000
.wait_vga:
    test dword [r13 + 0x6194E8], 2
    jz .evo_core
    mov edi, 100
    mov esi, 200
    mov edx, K_TASK_UNINT
    call PLT.usleep_range_state
    dec r12d
    jnz .wait_vga
.evo_core:
    mov eax, ((FERMI_DISP_VRAM_BASE + FERMI_DISP_INST_OFF) shr 8) or 9
    mov [r13 + 0x610010], eax
    mov dword [r13 + 0x61002C], 0x00000370
    mov dword [r13 + 0x610028], 0
    mov eax, [r13 + 0x610200]
    mov ecx, eax
    and ecx, 0x009F0000
    cmp ecx, 0x00020000
    jne .chk_st3
    or eax, 0x00800000
    mov [r13 + 0x610200], eax
.chk_st3:
    mov eax, [r13 + 0x610200]
    mov ecx, eax
    and ecx, 0x003F0000
    cmp ecx, 0x00030000
    jne .set_pb
    or eax, 0x00600000
    mov [r13 + 0x610200], eax
.set_pb:
    mov eax, ((FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF) shr 8) or 1
    mov [r13 + 0x610204], eax
    mov dword [r13 + 0x610208], 0x00010000
    mov dword [r13 + 0x61020C], 0
    or dword [r13 + 0x610200], 0x10
    mov dword [r13 + 0x640000], 0
    mov dword [r13 + 0x610200], 0x01000013
    mov r12d, 2000
.wait_core:
    test dword [r13 + 0x610200], 0x80000000
    jz .core_ok
    mov edi, 100
    mov esi, 200
    mov edx, K_TASK_UNINT
    call PLT.usleep_range_state
    dec r12d
    jnz .wait_core
    mov edx, [r13 + 0x610200]
    test edx, 0x80000000
    jz .core_ok
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_evo_tmo]
    xor eax, eax
    call PLT._dev_warn
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    mov eax, -EBUSY
    jmp .ret

include 'fermi_bridge_evo_p2.inc'

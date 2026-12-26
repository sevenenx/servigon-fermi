; =============================================================================
; fermi_bridge_vram_init.asm - Pure FASM2 Ring-0 PRAMIN Probe & Shadow Cleanup
; ZERO BAR3 / ZERO GPU-MMU TLB.
; =============================================================================
format ELF64

include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PBFB_MEM_AMOUNT = 0x10F20C

extrn fermi_vram_rd32
extrn fermi_vram_wr32
extrn fermi_vram_flush
extrn mutex_lock
extrn mutex_unlock
extrn _dev_warn
extrn vfree

section '.rodata' align 8
klobj str_fb_ddr
    db 'fermi_bridge: DDR3 not initialized yet (run fermi-devinit); skipping PRAMIN/EVO', 10, 0
kendobj str_fb_ddr

klobj str_fb_probe
    db 'fermi_bridge: PRAMIN VRAM probe failed (got 0x%08x)', 10, 0
kendobj str_fb_probe

section '.text' executable align 16

; int fermi_vram_probe(struct fermi_dev *d)
kfunc fermi_vram_probe
    push rbx
    push r12
    push r13
    test rdi, rdi
    jz .enodev
    mov rax, [rdi + FDEV_BAR0]
    test rax, rax
    jz .enodev
    mov rbx, rdi
    mov ecx, [rax + NV_PBFB_MEM_AMOUNT]
    test ecx, ecx
    jnz .probe
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_fb_ddr]
    xor eax, eax
    call PLT._dev_warn
    mov eax, -EAGAIN
    jmp .ret
.probe:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    mov r12, FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF + 0xFF0
    mov rdi, rbx
    mov rsi, r12
    call PLT.fermi_vram_rd32
    mov r13d, eax               ; orig
    mov rdi, rbx
    mov rsi, r12
    mov edx, 0x5A3CC3A5
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    call PLT.fermi_vram_flush
    mov rdi, rbx
    mov rsi, r12
    call PLT.fermi_vram_rd32
    push rax                    ; save rb
    mov rdi, rbx
    mov rsi, r12
    mov edx, r13d
    call PLT.fermi_vram_wr32
    mov rdi, rbx
    call PLT.fermi_vram_flush
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    pop rdx                     ; rb
    cmp edx, 0x5A3CC3A5
    je .ok
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_fb_probe]
    xor eax, eax
    call PLT._dev_warn
    mov eax, -EIO
    jmp .ret
.ok:
    mov dword [rbx + FDEV_VRAM_RDY], 1
    xor eax, eax
    jmp .ret
.enodev:
    mov eax, -ENODEV
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_probe

; void fermi_vram_fini(struct fermi_dev *d)
kfunc fermi_vram_fini
    push rbx
    push r12
    test rdi, rdi
    jz .done
    mov rbx, rdi
    xor r12d, r12d
.loop:
    mov rdi, [rbx + FDEV_FB_SHADOW + r12*8]
    call PLT.vfree
    mov qword [rbx + FDEV_FB_SHADOW + r12*8], 0
    mov dword [rbx + FDEV_SH_PITCH + r12*4], 0
    mov dword [rbx + FDEV_SH_H + r12*4], 0
    inc r12d
    cmp r12d, FERMI_HEADS
    jb .loop
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_fini

kmod_noexec_stack

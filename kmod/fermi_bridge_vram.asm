; =============================================================================
; fermi_bridge_vram.asm - Pure FASM2 Ring-0 Zero-BAR3 PRAMIN VRAM Engine
; Unrolled 64-bit PRAMIN burst writes, ZERO BAR3 / ZERO GPU-MMU TLB.
; =============================================================================
format ELF64

include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PBUS_BAR0_WIN = 0x001700
NV_PRAMIN_BASE   = 0x700000
NV_PBFB_FLUSH    = 0x070000

extrn __udelay
extrn __cond_resched

section '.text' executable align 16

kfunc fermi_vram_flush
    push rbx
    push r12
    test rdi, rdi
    jz .done
    mov rbx, [rdi + FDEV_BAR0]
    test rbx, rbx
    jz .done
    mov dword [rbx + NV_PBFB_FLUSH], 1
    mov r12d, 2000
.loop:
    test dword [rbx + NV_PBFB_FLUSH], 3
    jz .done
    mov edi, 2
    call PLT.__udelay
    dec r12d
    jnz .loop
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_flush

kfunc fermi_vram_wr32
    mov rax, [rdi + FDEV_BAR0]
    mov r8d, [rax + NV_PBUS_BAR0_WIN]
    mov rcx, rsi
    shr rcx, 16
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    mov r9d, [rax + NV_PBUS_BAR0_WIN]       ; PCIe ordering barrier
    and esi, 0xFFFF
    mov [rax + rsi + NV_PRAMIN_BASE], edx
    mov [rax + NV_PBUS_BAR0_WIN], r8d
    mov r9d, [rax + NV_PBUS_BAR0_WIN]
    kret
kendfunc fermi_vram_wr32
kfunc fermi_vram_rd32
    mov rdx, [rdi + FDEV_BAR0]
    mov r8d, [rdx + NV_PBUS_BAR0_WIN]
    mov rcx, rsi
    shr rcx, 16
    mov [rdx + NV_PBUS_BAR0_WIN], ecx
    mov r9d, [rdx + NV_PBUS_BAR0_WIN]       ; PCIe ordering barrier
    and esi, 0xFFFF
    mov eax, [rdx + rsi + NV_PRAMIN_BASE]
    mov [rdx + NV_PBUS_BAR0_WIN], r8d
    mov r9d, [rdx + NV_PBUS_BAR0_WIN]
    kret
kendfunc fermi_vram_rd32
kfunc fermi_vram_zero
    push rbx
    push r12
    push r13
    push r14
    mov rbx, [rdi + FDEV_BAR0]
    mov r12, rsi
    mov r13d, edx
.outer:
    test r13d, r13d
    jz .done
    mov r14d, [rbx + NV_PBUS_BAR0_WIN]
    mov rcx, r12
    shr rcx, 16
    mov [rbx + NV_PBUS_BAR0_WIN], ecx
    mov eax, r12d
    and eax, 0xFFFF
    mov edx, 0x10000
    sub edx, eax
    cmp edx, r13d
    cmova edx, r13d
    lea rdi, [rbx + rax + NV_PRAMIN_BASE]
    mov ecx, edx
    shr ecx, 3
    xor eax, eax
    rep stosq
    test edx, 4
    jz .restore
    mov dword [rdi], 0
.restore:
    mov [rbx + NV_PBUS_BAR0_WIN], r14d
    mov eax, edx
    add r12, rax
    sub r13d, edx
    call PLT.__cond_resched
    jmp .outer
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_zero

kfunc fermi_pramin_write_span
    push rbx
    push r12
    mov rbx, [rdi + FDEV_BAR0]
    mov r10, rdx
    mov r11, rcx
    mov r12d, r8d
.outer:
    test r12d, r12d
    jz .done
    mov rax, r10
    shr rax, 16
    cmp eax, [rsi]
    je .same_win
    mov [rbx + NV_PBUS_BAR0_WIN], eax
    mov ecx, [rbx + NV_PBUS_BAR0_WIN]       ; PCIe ordering barrier
    mov [rsi], eax
.same_win:
    mov eax, r10d
    and eax, 0xFFFF
    mov edx, 0x10000
    sub edx, eax
    cmp edx, r12d
    cmova edx, r12d
    lea rdi, [rbx + rax + NV_PRAMIN_BASE]
    mov ecx, edx
    shr ecx, 5
    jz .rem8
.b32:
    mov rax, [r11]
    mov [rdi], rax
    mov rax, [r11 + 8]
    mov [rdi + 8], rax
    mov rax, [r11 + 16]
    mov [rdi + 16], rax
    mov rax, [r11 + 24]
    mov [rdi + 24], rax
    add r11, 32
    add rdi, 32
    dec ecx
    jnz .b32
.rem8:
    mov ecx, edx
    and ecx, 31
    shr ecx, 3
    jz .rem4
.b8:
    mov rax, [r11]
    mov [rdi], rax
    add r11, 8
    add rdi, 8
    dec ecx
    jnz .b8
.rem4:
    test edx, 4
    jz .next
    mov eax, [r11]
    mov [rdi], eax
    add r11, 4
.next:
    mov eax, edx
    add r10, rax
    sub r12d, edx
    jmp .outer
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_pramin_write_span


include 'fermi_bridge_vram_p2.inc'

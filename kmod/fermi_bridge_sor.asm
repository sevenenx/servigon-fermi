; =============================================================================
; fermi_bridge_sor.asm - Pure FASM2 Ring-0 DP ActiveSym TU/Watermark & SOR Power
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __udelay

section '.text' executable align 16

; static void d_msk(bar0=r12, reg=ecx, mask=edx, val=r8d) -> clobbers eax
klfunc sor_msk
    mov eax, [rdi + rsi]
    not edx
    and eax, edx
    not edx
    and ecx, edx
    or eax, ecx
    mov [rdi + rsi], eax
    kret
kendfunc sor_msk

; void fermi_dp_setup_sor(struct fermi_dev *d, struct fermi_dp_port *p, const struct fermi_evo_mode *m)
; Locals: -48=ratio(u64), -52=lkbps, -56=bdiff, -60=btu, -64=bvi, -68=bvf, -72=bva, -76=soff, -80=vs
kfunc fermi_dp_setup_sor
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    movzx eax, byte [rsi + DP_SOR_IDX]
    cmp eax, 1
    jb .done
    cmp eax, 3
    ja .done
    shl eax, 11                 ; soff = sor_idx * 0x800
    mov [rbp - 76], eax
    mov rbx, [rdi + FDEV_BAR0]
    mov r12, rsi                ; p
    mov r13, rdx                ; m
    cmp dword [r12 + DP_SINK_TYPE], FERMI_SINK_DP
    jne .try_tmds
    movzx ecx, byte [r12 + DP_LANES]
    test ecx, ecx
    jz .clock
    movzx eax, byte [r12 + DP_BW]
    test eax, eax
    jz .clock
    mov r8d, [r13 + EM_PCLK_KHZ]
    test r8d, r8d
    jz .clock
    imul eax, eax, 27000
    mov [rbp - 52], eax         ; lkbps
    mov rax, r8
    imul rax, 3
    xor edx, edx
    div rcx                     ; rate = pclk*3 / lanes
    imul rax, 100000
    mov ecx, [rbp - 52]
    xor edx, edx
    div rcx                     ; ratio = rate*100000 / lkbps
    mov [rbp - 48], rax
    mov dword [rbp - 60], 64    ; btu
    mov dword [rbp - 64], 0     ; bvi
    mov dword [rbp - 68], 0     ; bvf
    mov dword [rbp - 72], 0     ; bva
    mov dword [rbp - 56], 6400000 ; bdiff
    mov r14d, 64                ; tu = 64..32
.tu_loop:
    mov rax, [rbp - 48]
    imul rax, r14               ; tv = ratio * tu
    mov r15d, eax               ; tv (u32)
    mov ecx, 100000
    xor edx, edx
    div rcx                     ; eax = vi, edx = diff
    mov r8d, eax                ; vi
    imul r9d, eax, 100000       ; calc = vi * 100000
    mov r10d, edx               ; diff = tv - calc
    xor r11d, r11d              ; vf = 0
    xor esi, esi                ; va = 0
    cmp r10d, 50000
    jb .diff_lo
    mov ecx, 100000
    sub ecx, r10d
    mov eax, 100000
    xor edx, edx
    div ecx                     ; vf = 100000 / (100000 - diff)
    cmp eax, 15
    ja .diff_hi_ov
    mov r11d, eax
    mov esi, 1                  ; va = 1
    mov eax, 100000
    xor edx, edx
    div r11d
    mov ecx, 100000
    sub ecx, eax
    add r9d, ecx
    jmp .tu_eval
.diff_hi_ov:
    mov r11d, 1
    add r9d, 100000
    jmp .tu_eval
.diff_lo:
    test r10d, r10d
    jz .diff_zero
    mov eax, 100000
    xor edx, edx
    div r10d
    cmp eax, 15
    mov ecx, 15
    cmova eax, ecx
    mov r11d, eax
    mov eax, 100000
    xor edx, edx
    div r11d
    add r9d, eax
    jmp .tu_eval
.diff_zero:
    test r8d, r8d
    jz .tu_eval
    mov r11d, 1
    dec r8d
.tu_eval:
    cmp r9d, r15d
    jb .tu_next
    sub r9d, r15d
    cmp r9d, [rbp - 56]
    jae .tu_next
    mov [rbp - 56], r9d
    mov [rbp - 60], r14d
    mov [rbp - 64], r8d
    mov [rbp - 68], r11d
    mov [rbp - 72], esi

include 'fermi_bridge_sor_p2.inc'
include 'fermi_bridge_sor_p3.inc'

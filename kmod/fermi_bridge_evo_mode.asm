; =============================================================================
; fermi_bridge_evo_mode.asm - Pure FASM2 Ring-0 EVO VPLL, Push-Kick & Modeset
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

EVO_DMA_HANDLE = 0x00000001

extrn fermi_vram_wr32
extrn fermi_vram_copy_in
extrn fermi_vram_flush
extrn fermi_vram_fini
extrn fermi_dp_train_link
extrn fermi_dp_setup_sor
extrn fermi_dp_sor_power
extrn mutex_lock
extrn mutex_unlock
extrn usleep_range_state
extrn _dev_warn

section '.rodata' align 8
klobj str_em_err
    db 'fermi_bridge: EVO err mthd=0x%04x type=%u data=0x%08x', 10, 0
kendobj str_em_err

section '.text' executable align 16

; static void evo_vpll_set(struct fermi_dev *d, u8 head, u32 khz)
klfunc evo_vpll_set
    mov r8, [rdi + FDEV_BAR0]
    movzx r9d, sil
    mov r10d, 0x614140
    mov ecx, 0x614940
    test r9d, r9d
    cmovnz r10d, ecx
    cmp edx, 12000
    mov ecx, 12000
    cmovb edx, ecx
    mov r11d, edx               ; khz_clamped
    mov eax, 1000000
    xor edx, edx
    div r11d
    cmp eax, 1
    mov ecx, 1
    cmovb eax, ecx
    cmp eax, 63
    mov ecx, 63
    cmova eax, ecx
    mov esi, eax                ; P
    imul eax, r11d              ; tmp = khz * P
    mov r11d, eax               ; tmp
    mov ecx, 27000
    xor edx, edx
    div ecx                     ; eax = N, edx = rem
    cmp edx, 13500
    jae .n_ok
    cmp eax, 8
    jbe .n_ok
    dec eax
    imul ecx, eax, 27000
    mov edx, r11d
    sub edx, ecx
.n_ok:
    cmp eax, 8
    mov ecx, 8
    cmovb eax, ecx
    cmp eax, 255
    mov ecx, 255
    cmova eax, ecx
    mov r11d, eax               ; N
    mov eax, edx
    shl eax, 13
    add eax, 13500
    mov ecx, 27000
    xor edx, edx
    div ecx
    sub eax, 4096
    shl eax, 16                 ; fN << 16
    or dword [r8 + r10 + 0x0C], 0x100
    shl esi, 16
    shl r11d, 8
    or esi, r11d
    or esi, 1
    mov [r8 + r10 + 0x04], esi
    mov [r8 + r10 + 0x10], eax
    shl r9d, 11
    and dword [r8 + r9 + 0x614200], not 3
    kret
kendfunc evo_vpll_set

; static void evo_push_kick(d, words, n, head, p, m, off_sor)
; 7th arg off_sor at [rbp + 16]
klfunc evo_push_kick
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    mov rbx, rdi                ; d
    mov [rbp - 48], r8          ; p
    mov [rbp - 56], r9          ; m
    movzx r12d, cl              ; head
    mov r13d, edx               ; n
    mov r14, rsi                ; words
    mov eax, [rbx + FDEV_EVO_PUT]
    lea ecx, [rax + r13 + 2]
    cmp ecx, 1000
    jb .copy_pb
    mov rdi, rbx
    lea rsi, [rax*4 + FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF]
    mov edx, 0x20000000
    call PLT.fermi_vram_wr32
    mov dword [rbx + FDEV_EVO_PUT], 0
.copy_pb:
    mov eax, [rbx + FDEV_EVO_PUT]
    lea rsi, [rax*4 + FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF]
    mov rdi, rbx
    mov rdx, r14
    mov ecx, r13d
    shl ecx, 2
    call PLT.fermi_vram_copy_in
    add [rbx + FDEV_EVO_PUT], r13d
    mov rdi, rbx
    call PLT.fermi_vram_flush
    mov r14, [rbx + FDEV_BAR0]
    mov dword [rbx + FDEV_MODESET_BUSY], 1
    and dword [r14 + 0x000640], (not 0x04000000) ; mask PDISP MSI during SV1..3 modeset!
    mov eax, [rbx + FDEV_EVO_PUT]
    shl eax, 2
    mov [r14 + 0x640000], eax
    xor r13d, r13d              ; saw_sv = 0
    xor r15d, r15d              ; t = 0..2499
.sv_loop:
    mov eax, [r14 + 0x610020]
    test eax, 0x001F0000
    jz .chk_sv
    and eax, 0x001F0000
    mov [rbp - 60], eax
    mov edx, [r14 + 0x610080]
    mov r8d, [r14 + 0x610084]
    mov ecx, edx
    shr ecx, 12
    and ecx, 7
    and edx, 0xFFC
    mov rax, [rbx + FDEV_PDEV]
    lea rdi, [rax + OFF_PCI_DEV_DEV]
    lea rsi, [str_em_err]
    xor eax, eax
    call PLT._dev_warn
    mov eax, [rbp - 60]
    mov [r14 + 0x610020], eax
    mov dword [r14 + 0x610080], 0x90000000
.chk_sv:
    mov eax, [r14 + 0x610024]
    and eax, 0x70
    jz .no_sv
    or r13d, eax
    mov [r14 + 0x610024], eax
    mov [rbp - 60], eax         ; intr1
    test eax, 0x20
    jz .chk_sv3
    mov r8, [rbp - 48]          ; p
    mov r9, [rbp - 56]          ; m
    test r8, r8
    jz .chk_sv3
    test r9, r9
    jz .chk_sv3
    mov rdi, rbx
    mov esi, r12d
    mov edx, [r9 + EM_PCLK_KHZ]
    call evo_vpll_set
    mov r8, [rbp - 48]
    cmp dword [r8 + DP_SINK_TYPE], FERMI_SINK_DP
    jne .sv2_sor
    mov rdi, rbx
    mov rsi, r8
    mov r9, [rbp - 56]
    mov edx, [r9 + EM_PCLK_KHZ]
    call PLT.fermi_dp_train_link
.sv2_sor:
    mov rdi, rbx
    mov rsi, [rbp - 48]
    mov rdx, [rbp - 56]
    call PLT.fermi_dp_setup_sor

include 'fermi_bridge_evo_mode_p2.inc'
include 'fermi_bridge_evo_mode_p3.inc'

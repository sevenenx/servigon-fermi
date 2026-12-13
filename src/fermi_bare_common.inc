; =============================================================================
; fermi_bare_common.inc - Shared CLI, BAR0/BAR1 Open, Chip Guard & Monotonic ns
; =============================================================================

SYS_CLOCK_GETTIME = 228
CLOCK_MONOTONIC   = 1

bare_mono_ns:
    sub rsp, 16
    mov eax, SYS_CLOCK_GETTIME
    mov edi, CLOCK_MONOTONIC
    mov rsi, rsp
    syscall
    mov rax, qword [rsp + 0]
    imul rax, 1000000000
    add rax, qword [rsp + 8]
    add rsp, 16
    ret

; bare_open_gf108(rdi=rsp_at_entry) -> eax (0=ok, 1=args, 2=open, 3=chip), r15d=live
bare_open_gf108:
    cmp qword [rdi], 3
    jb .e_args
    mov r12, [rdi + 16]                      ; argv[1] = bar0_path
    mov r13, [rdi + 24]                      ; argv[2] = bar1_path
    xor r15d, r15d
    cmp qword [rdi], 4
    jb .open
    mov rax, [rdi + 32]
    cmp word [rax], '--'
    jne .open
    cmp byte [rax + 2], 'l'
    jne .open
    mov r15d, 1
.open:
    mov rdi, r12
    mov esi, NV_BAR0_FULL_SIZE
    lea rdx, [hal_ctx]
    call hal_bar0_open_rw
    test rax, rax
    js .e_open
    mov rdi, r13
    mov esi, 0x10000
    lea rdx, [bar1_ctx]
    call hal_bar1_open_rw
    test rax, rax
    js .e_open
    ; Safety guard: verify PMC_BOOT_0 chipset == GF108 (0x0C1) before ANY write!
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    shr eax, 20
    and eax, 0x1FF
    cmp eax, NV_CHIP_GF108
    jne .e_chip
    xor eax, eax
    ret
.e_args: mov eax, 1
         ret
.e_open: mov eax, 2
         ret
.e_chip: mov eax, 3
         ret

bare_close_bars:
    lea rdi, [bar1_ctx]
    call hal_bar1_close
    lea rdi, [hal_ctx]
    jmp hal_bar0_close

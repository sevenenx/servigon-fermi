; =============================================================================
; fermi_devinit.asm - Zero-Libc, Zero-RWX Ring-3 GF108M Cold-Boot DEVINIT
; Usage: fermi-devinit [bar0_path] [vbios_path] [--mock]
;   Initializes 1024 MiB DDR3 SDRAM, MPLL, PTIMER, PRI-Ring & PGRAPH without nouveau!
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_hal.inc'
include 'fermi_uio.inc'
include 'fermi_devinit_ops.inc'
include 'fermi_devinit_bios.inc'
include 'fermi_devinit_gpio.inc'
include 'fermi_devinit_ext.inc'
include 'fermi_devinit_exec.inc'
include 'fermi_devinit_post.inc'

_start:
    lea r12, [def_bar0]
    lea r13, [def_vbios]
    xor r14d, r14d                           ; mock flag (1=skip sleep)
    mov rbx, qword [rsp]
    cmp rbx, 2
    jb .open_all
    mov r12, qword [rsp + 16]
    cmp rbx, 3
    jb .open_all
    mov r13, qword [rsp + 24]
    cmp rbx, 4
    jb .open_all
    mov r14d, 1
.open_all:
    call di_check_ring0_live                 ; refuse DEVINIT if fermi_bridge is already live!
    mov rdi, r12
    mov esi, NV_BAR0_FULL_SIZE
    lea rdx, [hal_ctx]
    call hal_bar0_open_rw
    test rax, rax
    js .err_open
    mov eax, SYS_OPEN
    mov rdi, r13
    mov esi, O_RDONLY
    xor edx, edx
    syscall
    test rax, rax
    js .err_rom
    mov r15, rax
    mov eax, SYS_READ
    mov rdi, r15
    lea rsi, [vbios_buf]
    mov edx, 131072
    syscall
    mov r12, rax
    mov eax, SYS_CLOSE
    mov rdi, r15
    syscall
    cmp r12, 0x1000
    jb .err_rom

    ; Verify GF108 silicon (chipset == 0xC1)
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    shr eax, 20
    and eax, 0x1FF
    cmp eax, NV_CHIP_GF108
    jne .err_chip

    ; Init DiCtx & parse BIT 'I' / 'M'
    lea rbx, [di_ctx]
    lea rax, [hal_ctx]
    mov qword [rbx + DI_HAL], rax
    lea rax, [vbios_buf]
    mov qword [rbx + DI_ROM], rax
    mov dword [rbx + DI_ROM_LEN], r12d
    mov dword [rbx + DI_EXEC], 1
    mov dword [rbx + DI_NO_SLEEP], r14d
    mov rdi, rbx
    call di_parse_vbios
    test eax, eax
    js .err_rom

    ; Idempotent check: NEVER re-run script[0] / touch PLLs if already posted!
    lea rdi, [hal_ctx]
    mov esi, 0x0002240C
    call hal_mmio_rd32
    test eax, 2
    jnz .post_init

    ; Cold boot: unlock VGA CRTC, script[0], PGRAPH+PRI ring, script[1..N], unk_script
    mov rdi, rbx
    mov esi, 0x3F
    mov edx, 0x57
    call di_wrvgac
    mov r15, qword [rbx + DI_ROM]
    mov eax, dword [rbx + DI_SCRIPT_TBL]
    movzx esi, word [r15 + rax]
    test esi, esi
    jz .lock_vga
    mov dword [rbx + DI_EXEC], 1
    mov rdi, rbx
    call di_exec_script
    test eax, eax
    js .err_exec

    mov rdi, rbx
    call di_enable_engines_pre_ddr

    mov r12d, 1
.sc_lp:
    mov eax, dword [rbx + DI_SCRIPT_TBL]
    add rax, r15
    movzx esi, word [rax + r12*2]
    test esi, esi
    jz .run_unk
    mov dword [rbx + DI_EXEC], 1
    mov rdi, rbx
    call di_exec_script
    test eax, eax
    js .err_exec
    inc r12d
    jmp .sc_lp
.run_unk:
    mov esi, dword [rbx + DI_UNK_SCRIPT]
    test esi, esi
    jz .lock_vga
    mov dword [rbx + DI_EXEC], 1
    mov rdi, rbx
    call di_exec_script
.lock_vga:
    mov rdi, rbx
    mov esi, 0x3F
    mov edx, 0x99
    call di_wrvgac

.post_init:
    mov rdi, rbx
    call di_post_engine_setup
    lea rdi, [hal_ctx]
    call di_print_report
    lea rdi, [hal_ctx]
    call hal_bar0_close
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.err_open: mov edi, 2
    jmp .die
.err_rom:  mov edi, 3
    jmp .die
.err_chip: mov edi, 4
    jmp .die
.err_exec: mov edi, 5
.die:
    mov eax, SYS_EXIT
    syscall

segment readable writeable

def_bar0   db '/sys/bus/pci/devices/0000:01:00.0/resource0', 0
def_vbios  db '/var/lib/fermi-drv/gf108m_vbios.rom', 0
s_di_pci_drv db '/sys/bus/pci/devices/0000:01:00.0/driver', 0
s_di_r0_clash db 'fermi-devinit: FATAL: Ring-0 fermi_bridge active; refusing to run DEVINIT on live GPU!', 10, 0
s_ok       db 'fermi-devinit: PASS 0x2240c=', 0
s_vram     db ' pbfb_part_mib=', 0
s_therm    db ' therm_c=', 0
s_wr       db ' mmio_writes=', 0
s_nl       db 10, 0
align 4
gpio_drv_regs dd 0x0000E104, 0x0000E108, 0x0000E280, 0x0000E284
gpio_rst_regs dd 0x0000E100, 0x0000E28C
align 8
hal_ctx    rb HAL_CTX_SIZE
di_ctx     rb DI_CTX_SIZE
vbios_buf  rb 131072
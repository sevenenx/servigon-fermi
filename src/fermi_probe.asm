; =============================================================================
; fermi_probe.asm - Zero-libc Strict Read-Only GF100/GF108 BAR0 Hardware Probe
; Usage: fermi-probe [bar0_path]  (default: /sys/bus/pci/devices/0000:01:00.0/resource0)
; Security invariant: O_RDONLY + PROT_READ only, 0 MMIO writes ever.
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_hal.inc'
include 'probe_io.inc'

_start:
    lea r12, [default_bar0_path]
    cmp qword [rsp], 2
    jb .open_bar0
    mov r12, [rsp + 16]
.open_bar0:
    mov rdi, r12
    mov esi, NV_BAR0_PROBE_SIZE
    lea rdx, [hal_ctx]
    call hal_bar0_open_ro
    test rax, rax
    js .err_open

    lea rdi, [s_hdr]
    call io_puts
    mov rdi, r12
    call io_puts
    lea rdi, [s_nl]
    call io_puts

    ; 1. PMC_BOOT_0 (chipset + stepping)
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    mov r13d, eax
    lea rdi, [s_boot0]
    mov esi, r13d
    call print_kv_hex
    mov r14d, r13d
    shr r14d, 20
    and r14d, 0x1FF
    lea rdi, [s_chip]
    mov esi, r14d
    call print_kv_hex
    cmp r14d, NV_CHIP_GF108
    jne .chk_off
    lea rdi, [s_gf108]
    call io_puts
    jmp .step_pr
.chk_off:
    cmp r13d, 0xFFFFFFFF
    jne .step_pr
    lea rdi, [s_off]
    call io_puts
.step_pr:
    lea rdi, [s_step]
    mov esi, r13d
    and esi, 0xFF
    call print_kv_hex
    lea rdi, [s_nl]
    call io_puts

    ; 2. PMC_ENABLE & PMC_INTR_HOST
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_ENABLE
    call hal_mmio_rd32
    lea rdi, [s_pmcen]
    mov esi, eax
    call print_kv_hex
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_INTR_HOST
    call hal_mmio_rd32
    lea rdi, [s_intr]
    mov esi, eax
    call print_kv_hex
    lea rdi, [s_nl]
    call io_puts

    ; 3. PTIMER (t0, brief pause, t1)
    lea rdi, [hal_ctx]
    call read_ptimer64
    mov r14, rax
    mov ecx, 2000
.spin:
    pause
    dec ecx
    jnz .spin
    lea rdi, [hal_ctx]
    call read_ptimer64
    mov r15, rax
    sub r15, r14
    lea rdi, [s_timer]
    mov rsi, r14
    call print_kv_u64
    lea rdi, [s_delta]
    mov rsi, r15
    call print_kv_u64
    lea rdi, [s_nl]
    call io_puts

    ; 4. PBFB_MEM_AMOUNT (VRAM MiB) & 5. PTHERM_TEMP (deg C)
    lea rdi, [hal_ctx]
    mov esi, NV_PBFB_MEM_AMOUNT
    call hal_mmio_rd32
    mov edx, eax
    mov esi, eax
    lea rdi, [s_vram]
    call print_u64_raw

    lea rdi, [hal_ctx]
    mov esi, NV_PTHERM_TEMP
    call hal_mmio_rd32
    mov edx, eax
    mov esi, eax
    and esi, 0x1FF
    lea rdi, [s_therm]
    call print_u64_raw

    ; 6. Golden Hardware Snapshot (PTOP, GPCPLL, PBUS, PFIFO, FECS - all STRICT_RO)
    call print_golden_snapshot

    ; 7. Audit write counter (guaranteed 0)
    lea rdi, [s_wr]
    mov rsi, qword [hal_ctx + HAL_WR_COUNT]
    call print_kv_u64
    lea rdi, [s_nl]
    call io_puts

    lea rdi, [hal_ctx]
    call hal_bar0_close
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.err_open:
    lea rdi, [s_err]
    call io_eputs
    mov rdi, r12
    call io_eputs
    lea rdi, [s_nl]
    call io_eputs
    mov eax, SYS_EXIT
    mov edi, 2
    syscall

segment readable writeable

default_bar0_path db '/sys/bus/pci/devices/0000:01:00.0/resource0', 0
s_hdr   db 'fermi-probe (STRICT_RO) bar0=', 0
s_boot0 db 'pmc_boot0=', 0
s_chip  db ' chipset=', 0
s_gf108 db ' (GF108/Fermi sm_21)', 0
s_off   db ' (OFF/D3cold)', 0
s_step  db ' stepping=', 0
s_pmcen db 'pmc_enable=', 0
s_intr  db ' pmc_intr=', 0
s_timer db 'ptimer_ns=', 0
s_delta db ' delta_ns=', 0
s_vram  db 'vram_mib=', 0
s_therm db 'therm_c=', 0
s_raw   db ' (raw=', 0
s_rparen db ')', 10, 0
s_wr    db 'mmio_writes=', 0
s_ptop  db 'ptop: gpcs=', 0
s_tpcs  db ' tpcs=', 0
s_fbps  db ' fbps=', 0
s_totv  db ' total_vram_mib=', 0
s_pll   db 'gpcpll: cfg=', 0
s_coef  db ' coeff=', 0
s_pm    db ' M=', 0
s_pn    db ' N=', 0
s_pp    db ' P=', 0
s_pbus  db 'pbus: bar0_win=', 0
s_b1    db ' bar1_blk=', 0
s_b3    db ' bar3_blk=', 0
s_pfifo db 'pfifo: en=', 0
s_fb1   db ' bar1_base=', 0
s_fecs  db ' fecs_cpuctl=', 0
s_err   db 'fermi-probe: failed to open read-only: ', 0
s_nl    db 10, 0

align 8
hal_ctx rb HAL_CTX_SIZE

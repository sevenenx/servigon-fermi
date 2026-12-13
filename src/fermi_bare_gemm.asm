; =============================================================================
; fermi_bare_gemm.asm - 100% Nouveau-Free Bare-Metal GF108M SGEMM/DGEMM Bench
; Usage: fermi-bare-gemm <bar0_path> <bar1_wc_path> [--live]
;   Zero libc, zero RWX, zero syscalls per kernel launch (persistent BAR1 ring)!
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_hal.inc'
include 'fermi_uio.inc'
include 'fermi_pramin.inc'
include 'fermi_mmu.inc'
include 'fermi_fifo.inc'
include 'fermi_cp_init.inc'
include 'fermi_compute.inc'
include 'fermi_pfifo_hw.inc'
include 'fermi_pfifo.inc'
include 'fermi_bar1.inc'
include 'fermi_falcon.inc'
include 'fermi_pgraph.inc'
include 'fermi_clk.inc'
include 'fermi_gemm_util.inc'
include 'fermi_gemm_fp64.inc'
include 'fermi_bare_gemm_rt.inc'
include 'fermi_bare_gemm_run.inc'
include 'fermi_bare_gemm_bench.inc'

_start:
    mov rdi, rsp
    call bg_open_and_init
    test eax, eax
    jnz .die_code

    lea rdi, [s_hdr]
    call io_puts
    cmp dword [bg_want_boost], 0
    je .show_boot
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_boost_turbo
    test eax, eax
    js .fail31
    lea rdi, [s_cturb]
    call io_puts
    jmp .show_therm
.show_boot:
    lea rdi, [s_cboot]
    call io_puts
.show_therm:
    lea rdi, [s_therm]
    call io_puts
    lea rdi, [hal_ctx]
    mov esi, NV_PTHERM_TEMP
    call hal_mmio_rd32
    and eax, 0x1FF
    mov edi, eax
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts

    ; 0. Warm Persistent-Channel Launch+Sync Latency (10x empty nv_exit kernels)
    call clock_mono_ns
    mov r14, rax
    mov ebp, 10
.lat_lp:
    mov edi, GEMM_OFF_NOOP
    xor esi, esi
    mov edx, 1
    xor ecx, ecx
    mov r8d, 32
    mov r9d, 1
    call run_timed_kernel
    test rax, rax
    js .fail11
    dec ebp
    jnz .lat_lp
    call clock_mono_ns
    sub rax, r14
    xor edx, edx
    mov rcx, 100
    div rcx
    push rax
    lea rdi, [s_lat]
    call io_puts
    pop rdi
    call print_fixed2
    lea rdi, [s_nl]
    call io_puts

    ; 1. SGEMM 256x256: 1x1 baseline vs 4x4 register-blocked turbo
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov edx, 256
    call fill_sgemm
    sfence
    mov edi, GEMM_OFF_SGEMM
    mov esi, 256
    mov edx, 16
    mov ecx, 2048
    lea r8, [s_s256]
    call bench_sgemm
    test eax, eax
    jnz .die_code
    mov edi, GEMM_OFF_SG4X4
    mov esi, 256
    mov edx, 4
    mov ecx, 8448
    lea r8, [s_4256]
    call bench_sgemm
    test eax, eax
    jnz .die_code

    ; 2. SGEMM 512x512: 1x1 baseline vs 4x4 register-blocked turbo
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov edx, 512
    call fill_sgemm
    sfence
    mov edi, GEMM_OFF_SGEMM
    mov esi, 512
    mov edx, 32
    mov ecx, 2048
    lea r8, [s_s512]
    call bench_sgemm
    test eax, eax
    jnz .die_code
    mov edi, GEMM_OFF_SG4X4
    mov esi, 512
    mov edx, 8
    mov ecx, 8448
    lea r8, [s_4512]
    call bench_sgemm
    test eax, eax
    jnz .die_code

    ; 3. DGEMM 128x128 (IEEE-754 FP64)
    call bench_dgemm_128
    test eax, eax
    jnz .die_code

    cmp dword [clk_boost_active], 0
    je .close_ok
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
    lea rdi, [s_crest]
    call io_puts
.close_ok:
    lea rdi, [bar1_ctx]
    call hal_bar1_close
    lea rdi, [hal_ctx]
    call hal_bar0_close
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.fail31:
    mov eax, 31
    jmp .die_code
.fail11:
    mov eax, 11
.die_code:
    push rax
    cmp dword [clk_boost_active], 0
    je .no_rest
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
.no_rest:
    lea rdi, [s_fail]
    call io_eputs
    pop rdi
    push rdi
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts
    pop rdi
    mov eax, SYS_EXIT
    syscall

segment readable writeable

include 'fermi_bare_gemm_data.inc'

; =============================================================================
; fermi_gemm.asm - Zero-libc Live GF108M Shared-Memory SGEMM/DGEMM Benchmark
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_fifo.inc'
include 'fermi_cp_init.inc'
include 'fermi_compute.inc'
include 'fermi_drm_abi.inc'
include 'fermi_gemm_util.inc'
include 'fermi_gemm_fp64.inc'
include 'fermi_gemm_run.inc'

; bench_sgemm(edi=code_off, esi=N, edx=grid, ecx=shared, r8=label) -> eax(0=ok)
bench_sgemm:
    push r12
    push r15
    mov r12, r8
    push rsi
    mov r8d, 16
    mov r9d, 16
    call run_timed_kernel
    pop rcx                                  ; N
    test rax, rax
    js .err_run
    mov r15, rax
    push rcx
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    call verify_sgemm
    pop rdx                                  ; N
    test eax, eax
    jnz .err_ver
    mov rdi, r12
    mov rsi, r15
    call print_gemm_line
    xor eax, eax
    pop r15
    pop r12
    ret
.err_run:
    mov eax, 11
    pop r15
    pop r12
    ret
.err_ver:
    mov eax, 21
    pop r15
    pop r12
    ret

_start:
    lea rdi, [default_render_node]
    cmp qword [rsp], 2
    jb .init
    mov rdi, [rsp + 16]
.init:
    call init_gemm_gpu
    test eax, eax
    jnz .fail

    lea rdi, [s_hdr]
    call io_puts

    ; 0. Launch+Sync Latency Benchmark (10 empty kernel runs)
    call clock_mono_ns
    mov r15, rax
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
    js .fail
    dec ebp
    jnz .lat_lp
    call clock_mono_ns
    sub rax, r15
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
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov edx, 128
    call fill_dgemm
    mov edi, GEMM_OFF_DGEMM
    mov esi, 128
    mov edx, 8
    mov ecx, 4096
    mov r8d, 16
    mov r9d, 16
    call run_timed_kernel
    test rax, rax
    js .fail
    mov r15, rax
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov ecx, 128
    call verify_dgemm
    test eax, eax
    jnz .fail_ver
    lea rdi, [s_d128]
    mov rsi, r15
    mov edx, 128
    call print_gemm_line

    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.fail_ver:
    mov eax, 21
    jmp .die_code
.fail:
    mov eax, 11
.die_code:
    mov edi, eax
    push rdi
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

include 'fermi_gemm_data.inc'

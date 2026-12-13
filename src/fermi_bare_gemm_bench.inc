; =============================================================================
; fermi_bare_gemm_bench.inc - Bare-Metal SGEMM/DGEMM Runner & GFLOPS Printer
; =============================================================================

; print_gemm_line(rdi=label, rsi=gpu_ns, edx=N)
print_gemm_line:
    push r12
    push r13
    mov r12, rsi
    mov r13d, edx
    call io_puts
    mov rdi, r12
    call io_put_u64
    lea rdi, [s_gf]
    call io_puts
    mov rax, r13
    imul rax, r13
    imul rax, r13
    imul rax, 200
    mov rcx, r12
    test rcx, rcx
    jnz .div
    mov ecx, 1
.div:
    xor edx, edx
    div rcx
    mov rdi, rax
    call print_fixed2
    lea rdi, [s_pass]
    call io_puts
    pop r13
    pop r12
    ret

; bench_sgemm(edi=code_off, esi=N, edx=grid, ecx=shared, r8=label) -> eax(0=ok)
bench_sgemm:
    push r12
    push r14
    mov r12, r8
    push rsi
    mov r8d, 16
    mov r9d, 16
    call run_timed_kernel
    pop rcx                                  ; N
    test rax, rax
    js .err_run
    mov r14, rax                             ; gpu_ns
    test r15d, r15d
    jz .skip_ver
    push rcx
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    call verify_sgemm
    pop rdx
    test eax, eax
    jnz .err_ver
    mov rdi, r12
    mov rsi, r14
    call print_gemm_line
    jmp .ok
.skip_ver:
    mov rdi, r12
    call io_puts
    lea rdi, [s_sim]
    call io_puts
.ok:
    xor eax, eax
    pop r14
    pop r12
    ret
.err_run:
    mov eax, 11
    pop r14
    pop r12
    ret
.err_ver:
    mov eax, 21
    pop r14
    pop r12
    ret

; bench_dgemm_128() -> eax (0=ok, 11=run, 21=verify)
bench_dgemm_128:
    push r14
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov edx, 128
    call fill_dgemm
    sfence
    mov edi, GEMM_OFF_DGEMM
    mov esi, 128
    mov edx, 8
    mov ecx, 4096
    mov r8d, 16
    mov r9d, 16
    call run_timed_kernel
    test rax, rax
    js .e11
    mov r14, rax
    test r15d, r15d
    jz .sim
    lea rdi, [rbx + GEMM_OFF_A]
    lea rsi, [rbx + GEMM_OFF_B]
    mov ecx, 128
    call verify_dgemm
    test eax, eax
    jnz .e21
    lea rdi, [s_d128]
    mov rsi, r14
    mov edx, 128
    call print_gemm_line
    xor eax, eax
    pop r14
    ret
.sim:
    lea rdi, [s_d128]
    call io_puts
    lea rdi, [s_sim]
    call io_puts
    xor eax, eax
    pop r14
    ret
.e11:
    mov eax, 11
    pop r14
    ret
.e21:
    mov eax, 21
    pop r14
    ret

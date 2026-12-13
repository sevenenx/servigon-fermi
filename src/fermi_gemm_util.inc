; =============================================================================
; fermi_gemm_util.inc - Timing, Fixed-Point Print & FP32 SGEMM Verifier
; =============================================================================

SYS_CLOCK_GETTIME = 228
CLOCK_MONOTONIC   = 1

; clock_mono_ns() -> rax (64-bit monotonic nanoseconds)
clock_mono_ns:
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

; print_fixed2(rdi=val_x100) -> prints "INT.DD" to stdout
print_fixed2:
    push rbx
    mov rax, rdi
    xor edx, edx
    mov rcx, 100
    div rcx
    mov rbx, rdx
    mov rdi, rax
    call io_put_u64
    lea rdi, [s_dot]
    call io_puts
    cmp rbx, 10
    jae .two
    lea rdi, [s_zero]
    call io_puts
.two:
    mov rdi, rbx
    call io_put_u64
    pop rbx
    ret

; fill_sgemm(rdi=A, rsi=B, edx=N) - deterministic exact quarter-float matrices
fill_sgemm:
    mov r10d, edx
    movss xmm2, dword [f32_quarter]
    xor r8d, r8d
.row_lp:
    cmp r8d, r10d
    jae .done
    xor r9d, r9d
.col_lp:
    cmp r9d, r10d
    jae .next_row
    mov eax, r8d
    imul eax, r10d
    add eax, r9d
    mov ecx, r8d
    add ecx, r9d
    and ecx, 7
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm2
    movss dword [rdi + rax*4], xmm0
    lea ecx, [r8d + r8d*2]
    add ecx, r9d
    and ecx, 7
    cvtsi2ss xmm1, ecx
    mulss xmm1, xmm2
    movss dword [rsi + rax*4], xmm1
    inc r9d
    jmp .col_lp
.next_row:
    inc r8d
    jmp .row_lp
.done:
    ret

; verify_sgemm(rdi=A, rsi=B, ecx=N) -> eax (0=PASS, 32 distributed points)
verify_sgemm:
    push rbx
    push r12
    push r13
    mov r12d, ecx
    xor r13d, r13d
.smp_lp:
    cmp r13d, 32
    jae .ok
    mov eax, r13d
    imul eax, 7
    xor edx, edx
    div r12d
    mov r8d, edx
    mov eax, r13d
    imul eax, 13
    add eax, 3
    xor edx, edx
    div r12d
    mov r9d, edx
    pxor xmm0, xmm0
    xor ecx, ecx
.k_lp:
    cmp ecx, r12d
    jae .chk
    mov eax, r8d
    imul eax, r12d
    add eax, ecx
    movss xmm1, dword [rdi + rax*4]
    mov eax, ecx
    imul eax, r12d
    add eax, r9d
    mulss xmm1, dword [rsi + rax*4]
    addss xmm0, xmm1
    inc ecx
    jmp .k_lp
.chk:
    mov eax, r8d
    imul eax, r12d
    add eax, r9d
    movd ebx, xmm0
    mov r10, qword [bo_vram + BO_CPU_PTR]
    cmp ebx, dword [r10 + GEMM_OFF_C + rax*4]
    jne .bad
    inc r13d
    jmp .smp_lp
.ok:
    xor eax, eax
    jmp .ret
.bad:
    mov eax, 1
.ret:
    pop r13
    pop r12
    pop rbx
    ret

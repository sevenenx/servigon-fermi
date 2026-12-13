; =============================================================================
; fermi_gemm_fp64.inc - Deterministic FP64 DGEMM Input Filler & SSE2 Verifier
; =============================================================================

; fill_dgemm(rdi=A, rsi=B, edx=N)
fill_dgemm:
    mov r10d, edx
    movsd xmm2, qword [f64_quarter]
    xor r8d, r8d
.r_lp:
    cmp r8d, r10d
    jae .done
    xor r9d, r9d
.c_lp:
    cmp r9d, r10d
    jae .nr
    mov eax, r8d
    imul eax, r10d
    add eax, r9d
    mov ecx, r8d
    add ecx, r9d
    and ecx, 7
    cvtsi2sd xmm0, ecx
    mulsd xmm0, xmm2
    movsd qword [rdi + rax*8], xmm0
    lea ecx, [r8d + r8d*2]
    add ecx, r9d
    and ecx, 7
    cvtsi2sd xmm1, ecx
    mulsd xmm1, xmm2
    movsd qword [rsi + rax*8], xmm1
    inc r9d
    jmp .c_lp
.nr:
    inc r8d
    jmp .r_lp
.done:
    ret

; verify_dgemm(rdi=A, rsi=B, ecx=N) -> eax (0=PASS, 32 distributed points)
verify_dgemm:
    push rbx
    push r12
    push r13
    mov r12d, ecx
    xor r13d, r13d
.s_lp:
    cmp r13d, 32
    jae .ok
    mov eax, r13d
    imul eax, 5
    xor edx, edx
    div r12d
    mov r8d, edx
    mov eax, r13d
    imul eax, 11
    add eax, 1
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
    movsd xmm1, qword [rdi + rax*8]
    mov eax, ecx
    imul eax, r12d
    add eax, r9d
    mulsd xmm1, qword [rsi + rax*8]
    addsd xmm0, xmm1
    inc ecx
    jmp .k_lp
.chk:
    mov eax, r8d
    imul eax, r12d
    add eax, r9d
    movq rbx, xmm0
    mov r10, qword [bo_vram + BO_CPU_PTR]
    cmp rbx, qword [r10 + GEMM_OFF_C + rax*8]
    jne .bad
    inc r13d
    jmp .s_lp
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

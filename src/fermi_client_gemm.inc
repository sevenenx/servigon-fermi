; =============================================================================
; fermi_client_gemm.inc - Remote IPC SGEMM 4x4 (512 & 1024) + DGEMM 128
; =============================================================================

; cli_bench_sg4x4(edi=N, rsi=label) -> eax (0=ok)
cli_bench_sg4x4:
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi                            ; N (512 or 1024)
    mov r13, rsi                             ; label
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    mov rdi, rbx                             ; A @ +0x000000
    lea rsi, [rbx + 0x400000]                ; B @ +0x400000
    mov edx, r12d
    call fill_sgemm
    ; Upload A & B to daemon VRAM heap (+0x000000, +0x400000)
    mov eax, r12d
    imul eax, r12d
    shl eax, 2                               ; mat_bytes = N*N*4
    mov r14d, eax
    xor edi, edi
    mov rsi, rbx
    mov edx, r14d
    call cli_write_vram
    test eax, eax
    jnz .err11
    mov edi, 0x400000
    lea rsi, [rbx + 0x400000]
    mov edx, r14d
    call cli_write_vram
    test eax, eax
    jnz .err11
    ; Build CB0 = { A_va, B_va, C_va, N, 0 } & launch sgemm4x4_sm21!
    mov rax, qword [cli_heap_va]
    mov qword [cb_buf + 0], rax
    lea rcx, [rax + 0x400000]
    mov qword [cb_buf + 8], rcx
    lea rcx, [rax + 0x800000]
    mov qword [cb_buf + 16], rcx
    mov dword [cb_buf + 24], r12d
    mov dword [cb_buf + 28], 0
    mov esi, FIPC_OP_LAUNCH
    call cli_req_zero
    mov eax, r12d
    shr eax, 6                               ; grid = N / 64 (8 for 512, 16 for 1024)
    mov dword [cli_req + FREQ_A0], CODE_OFF_SG4X4
    mov dword [cli_req + FREQ_A1], eax
    mov dword [cli_req + FREQ_A2], eax
    mov dword [cli_req + FREQ_A3], 1
    mov dword [cli_req + FREQ_A4], 16
    mov dword [cli_req + FREQ_A5], 16
    mov dword [cli_req + FREQ_A6], 1
    mov dword [cli_req + FREQ_A7], 48
    mov dword [cli_req + FREQ_A8], 8448
    lea rdi, [cb_buf]
    mov esi, 8
    call cli_launch
    test rax, rax
    js .err11
    test rax, rax
    jz .sim
    push rax                                 ; save gpu_ns
    ; Download C & verify 32 distributed points bit-exact!
    mov edi, 0x800000
    lea rsi, [rbx + 0x800000]
    mov edx, r14d
    call cli_read_vram
    test eax, eax
    jnz .err_pop
    mov rdi, rbx
    lea rsi, [rbx + 0x400000]
    mov ecx, r12d
    call verify_sgemm
    test eax, eax
    jnz .err21_pop
    pop rsi                                  ; gpu_ns
    mov rax, r12
    imul rax, r12
    imul rax, r12
    imul rax, 200                            ; 2*N^3 * 100
    mov rdi, r13
    mov rdx, rax
    lea rcx, [s_gf]
    call cli_print_rate
    xor eax, eax
    jmp .out
.sim:
    mov rdi, r13
    call io_puts
    lea rdi, [s_sim]
    call io_puts
    xor eax, eax
    jmp .out
.err_pop:
    pop rax
.err11:
    mov eax, 11
    jmp .out
.err21_pop:
    pop rax
    mov eax, 21
.out:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; cli_bench_dgemm128() -> eax (0=ok)
cli_bench_dgemm128:
    push rbx
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    mov rdi, rbx
    lea rsi, [rbx + 0x400000]
    mov edx, 128
    call fill_dgemm
    xor edi, edi
    mov rsi, rbx
    mov edx, 131072                          ; 128*128*8
    call cli_write_vram
    test eax, eax
    jnz .err11
    mov edi, 0x400000
    lea rsi, [rbx + 0x400000]
    mov edx, 131072
    call cli_write_vram
    test eax, eax
    jnz .err11
    mov rax, qword [cli_heap_va]
    mov qword [cb_buf + 0], rax
    lea rcx, [rax + 0x400000]
    mov qword [cb_buf + 8], rcx
    lea rcx, [rax + 0x800000]
    mov qword [cb_buf + 16], rcx
    mov dword [cb_buf + 24], 128
    mov dword [cb_buf + 28], 0
    mov esi, FIPC_OP_LAUNCH
    call cli_req_zero
    mov dword [cli_req + FREQ_A0], CODE_OFF_DGEMM
    mov dword [cli_req + FREQ_A1], 8
    mov dword [cli_req + FREQ_A2], 8
    mov dword [cli_req + FREQ_A3], 1
    mov dword [cli_req + FREQ_A4], 16
    mov dword [cli_req + FREQ_A5], 16
    mov dword [cli_req + FREQ_A6], 1
    mov dword [cli_req + FREQ_A7], 28
    mov dword [cli_req + FREQ_A8], 4096
    lea rdi, [cb_buf]
    mov esi, 8
    call cli_launch
    test rax, rax
    js .err11
    test rax, rax
    jz .sim
    push rax
    mov edi, 0x800000
    lea rsi, [rbx + 0x800000]
    mov edx, 131072
    call cli_read_vram
    test eax, eax
    jnz .err_pop
    mov rdi, rbx
    lea rsi, [rbx + 0x400000]
    mov ecx, 128
    call verify_dgemm
    test eax, eax
    jnz .err21_pop
    pop rsi
    lea rdi, [s_d128]
    mov rdx, 419430400                       ; 2*128^3 * 100
    lea rcx, [s_gf]
    call cli_print_rate
    xor eax, eax
    pop rbx
    ret
.sim:
    lea rdi, [s_d128]
    call io_puts
    lea rdi, [s_sim]
    call io_puts
    xor eax, eax
    pop rbx
    ret
.err_pop:
    pop rax
.err11:
    mov eax, 11
    pop rbx
    ret
.err21_pop:
    pop rax
    mov eax, 21
    pop rbx
    ret

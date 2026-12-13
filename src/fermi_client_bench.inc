; =============================================================================
; fermi_client_bench.inc - IPC Benchmarks: Hello32, 4MiB M2MF DMA, 1024 SGEMM
; =============================================================================

; cli_print_rate(rdi=label, rsi=gpu_ns, rdx=scaled_x100_num, rcx=unit_str)
cli_print_rate:
    push r12
    push r13
    push r14
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx
    call io_puts
    mov rdi, r12
    call io_put_u64
    mov rdi, r14
    call io_puts
    mov rax, r13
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
    pop r14
    pop r13
    pop r12
    ret

; cli_bench_hello_ipc() -> eax (0=ok) : 10x IPC hello_sm21 + verify 32 threads
cli_bench_hello_ipc:
    push rbx
    push r12
    mov rax, qword [cli_heap_va]
    mov qword [cb_buf + 0], rax
    mov qword [cb_buf + 8], 0
    call clock_mono_ns
    mov r12, rax
    mov ebx, 10
.lp:
    mov esi, FIPC_OP_LAUNCH
    call cli_req_zero
    mov dword [cli_req + FREQ_A0], CODE_OFF_HELLO
    mov dword [cli_req + FREQ_A1], 1         ; grid_x
    mov dword [cli_req + FREQ_A2], 1
    mov dword [cli_req + FREQ_A3], 1
    mov dword [cli_req + FREQ_A4], 32        ; block_x
    mov dword [cli_req + FREQ_A5], 1
    mov dword [cli_req + FREQ_A6], 1
    mov dword [cli_req + FREQ_A7], 16        ; gpr
    mov dword [cli_req + FREQ_A8], 0         ; shared
    lea rdi, [cb_buf]
    mov esi, 2
    call cli_launch
    test rax, rax
    js .err
    dec ebx
    jnz .lp
    call clock_mono_ns
    sub rax, r12
    xor edx, edx
    mov rcx, 100
    div rcx
    push rax
    ; Verify 32/32 threads when live (skip if daemon is in mock sim: gpu_ns==0)
    cmp qword [cli_rep + FREP_Q0], 0
    je .prt
    xor edi, edi
    mov rsi, qword [bo_vram + BO_CPU_PTR]
    mov edx, 128
    call cli_read_vram
    test eax, eax
    jnz .err_pop
    mov rsi, qword [bo_vram + BO_CPU_PTR]
    xor ecx, ecx
.chk:
    cmp ecx, 32
    jae .prt
    lea edx, [0x1337BE00 + ecx]
    cmp dword [rsi + rcx*4], edx
    jne .err_pop
    inc ecx
    jmp .chk
.prt:
    lea rdi, [s_ipc_lat]
    call io_puts
    pop rdi
    call print_fixed2
    lea rdi, [s_hello_ok]
    call io_puts
    xor eax, eax
    pop r12
    pop rbx
    ret
.err_pop:
    pop rax
.err:
    mov eax, 21
    pop r12
    pop rbx
    ret

; cli_bench_dma_4m() -> eax (0=ok) : 4 MiB VRAM->VRAM 0x9039 M2MF copy + verify
cli_bench_dma_4m:
    push rbx
    push r12
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    xor ecx, ecx
.fill:
    cmp ecx, 1048576                         ; 4 MiB = 1M dwords
    jae .wr
    lea eax, [0xA5000000 + ecx]
    mov dword [rbx + rcx*4], eax
    inc ecx
    jmp .fill
.wr:
    xor edi, edi
    mov rsi, rbx
    mov edx, 0x400000
    call cli_write_vram
    test eax, eax
    jnz .err
    mov esi, FIPC_OP_DMA_CPY
    call cli_req_zero
    mov dword [cli_req + FREQ_A0], 0x000000  ; src_off
    mov dword [cli_req + FREQ_A1], 0x400000  ; dst_off
    mov dword [cli_req + FREQ_A2], 0x400000  ; 4 MiB
    call cli_rpc_simple
    test eax, eax
    jnz .err
    mov r12, qword [cli_rep + FREP_Q0]       ; gpu_ns
    ; Read back & verify all 1,048,576 dwords bit-exact when live
    test r12, r12
    jz .sim
    mov edi, 0x400000
    lea rsi, [rbx + 0x400000]
    mov edx, 0x400000
    call cli_read_vram
    test eax, eax
    jnz .err
    xor ecx, ecx
.ver:
    cmp ecx, 1048576
    jae .prt
    lea eax, [0xA5000000 + ecx]
    cmp dword [rbx + 0x400000 + rcx*4], eax
    jne .err21
    inc ecx
    jmp .ver
.prt:
    ; GB/s x 100 = (4194304 * 100) / gpu_ns (exact decimal GB/s)
    lea rdi, [s_dma]
    mov rsi, r12
    mov rdx, 419430400
    lea rcx, [s_gbs]
    call cli_print_rate
    xor eax, eax
    pop r12
    pop rbx
    ret
.sim:
    lea rdi, [s_dma]
    call io_puts
    lea rdi, [s_sim]
    call io_puts
    xor eax, eax
    pop r12
    pop rbx
    ret
.err21:
    mov eax, 21
    pop r12
    pop rbx
    ret
.err:
    mov eax, 12
    pop r12
    pop rbx
    ret

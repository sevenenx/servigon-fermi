; =============================================================================
; fermi_client_ipc.inc - Zero-Libc Ring-3 IPC Client Wrappers (Socket Only)
; Needs ZERO PCI/BAR0/BAR1/root permissions — talks strictly via Unix socket!
; =============================================================================

; cli_req_zero(esi=op) - zeroes cli_req & sets magic + op
cli_req_zero:
    lea rdi, [cli_req]
    xor eax, eax
    mov ecx, FREQ_SIZE / 8
    rep stosq
    mov dword [cli_req + FREQ_MAGIC], FIPC_MAGIC
    mov dword [cli_req + FREQ_OP], esi
    ret

; cli_rpc_simple() -> eax (status from cli_rep, or -1 on socket error)
cli_rpc_simple:
    mov edi, dword [cli_fd]
    lea rsi, [cli_req]
    mov edx, FREQ_SIZE
    call sock_write_all
    test rax, rax
    js .err
    mov edi, dword [cli_fd]
    lea rsi, [cli_rep]
    mov edx, FREP_SIZE
    call sock_read_all
    test rax, rax
    js .err
    mov eax, dword [cli_rep + FREP_STATUS]
    ret
.err:
    mov eax, -1
    ret

; cli_write_vram(edi=heap_off, rsi=src_ptr, edx=len) -> eax
cli_write_vram:
    push rbx
    push r12
    mov rbx, rsi
    mov r12d, edx
    push rdi
    mov esi, FIPC_OP_WR_VRAM
    call cli_req_zero
    pop rdi
    mov dword [cli_req + FREQ_A0], edi
    mov dword [cli_req + FREQ_A1], r12d
    mov edi, dword [cli_fd]
    lea rsi, [cli_req]
    mov edx, FREQ_SIZE
    call sock_write_all
    test rax, rax
    js .err
    mov edi, dword [cli_fd]
    mov rsi, rbx
    mov edx, r12d
    call sock_write_all
    test rax, rax
    js .err
    mov edi, dword [cli_fd]
    lea rsi, [cli_rep]
    mov edx, FREP_SIZE
    call sock_read_all
    test rax, rax
    js .err
    mov eax, dword [cli_rep + FREP_STATUS]
    pop r12
    pop rbx
    ret
.err:
    mov eax, -1
    pop r12
    pop rbx
    ret

; cli_read_vram(edi=heap_off, rsi=dst_ptr, edx=len) -> eax
cli_read_vram:
    push rbx
    push r12
    mov rbx, rsi
    mov r12d, edx
    push rdi
    mov esi, FIPC_OP_RD_VRAM
    call cli_req_zero
    pop rdi
    mov dword [cli_req + FREQ_A0], edi
    mov dword [cli_req + FREQ_A1], r12d
    call cli_rpc_simple
    test eax, eax
    jnz .out
    mov edi, dword [cli_fd]
    mov rsi, rbx
    mov edx, r12d
    call sock_read_all
    test rax, rax
    js .err
    xor eax, eax
    jmp .out
.err:
    mov eax, -1
.out:
    pop r12
    pop rbx
    ret

; cli_upload_code(edi=code_off, rsi=src_ptr, edx=len) -> eax
cli_upload_code:
    push rbx
    push r12
    mov rbx, rsi
    mov r12d, edx
    push rdi
    mov esi, FIPC_OP_UP_CODE
    call cli_req_zero
    pop rdi
    mov dword [cli_req + FREQ_A0], edi
    mov dword [cli_req + FREQ_A1], r12d
    mov edi, dword [cli_fd]
    lea rsi, [cli_req]
    mov edx, FREQ_SIZE
    call sock_write_all
    test rax, rax
    js .err
    mov edi, dword [cli_fd]
    mov rsi, rbx
    mov edx, r12d
    call sock_write_all
    test rax, rax
    js .err
    mov edi, dword [cli_fd]
    lea rsi, [cli_rep]
    mov edx, FREP_SIZE
    call sock_read_all
    test rax, rax
    js .err
    mov eax, dword [cli_rep + FREP_STATUS]
    pop r12
    pop rbx
    ret
.err:
    mov eax, -1
    pop r12
    pop rbx
    ret

; cli_launch(rdi=cb0_ptr, esi=cb0_words) -> rax = gpu_ns (or <0 err)
; Expects cli_req FREQ_A0..A8 already set by caller!
cli_launch:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    mov dword [cli_req + FREQ_MAGIC], FIPC_MAGIC
    mov dword [cli_req + FREQ_OP], FIPC_OP_LAUNCH
    mov dword [cli_req + FREQ_A9], r12d
    mov edi, dword [cli_fd]
    lea rsi, [cli_req]
    mov edx, FREQ_SIZE
    call sock_write_all
    test rax, rax
    js .err
    test r12d, r12d
    jz .rd
    mov edi, dword [cli_fd]
    mov rsi, rbx
    mov edx, r12d
    shl edx, 2
    call sock_write_all
    test rax, rax
    js .err
.rd:
    mov edi, dword [cli_fd]
    lea rsi, [cli_rep]
    mov edx, FREP_SIZE
    call sock_read_all
    test rax, rax
    js .err
    cmp dword [cli_rep + FREP_STATUS], 0
    jne .err
    mov rax, qword [cli_rep + FREP_Q0]
    pop r12
    pop rbx
    ret
.err:
    mov rax, -1
    pop r12
    pop rbx
    ret

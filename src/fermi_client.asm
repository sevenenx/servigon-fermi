; =============================================================================
; fermi_client.asm - Unprivileged Ring-3 GPU Compute & DMA IPC Client
; Usage: fermi-client <unix_sock_path> [--boost] [--shutdown]
;   Zero libc, zero RWX, ZERO PCI/BAR0/BAR1/root access!
;   Tests: 10x hello_sm21 IPC, 4 MiB M2MF DMA, SGEMM 4x4 512 & 1024, DGEMM 128!
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_ipc.inc'
include 'fermi_gemm_util.inc'
include 'fermi_gemm_fp64.inc'
include 'fermi_client_ipc.inc'
include 'fermi_client_bench.inc'
include 'fermi_client_gemm.inc'

_start:
    cmp qword [rsp], 2
    jb .e1
    mov r12, [rsp + 16]                      ; argv[1] = sock_path
    mov rcx, qword [rsp]
    mov rdx, 2
.arg_lp:
    cmp rdx, rcx
    jae .alloc
    mov rax, [rsp + 8 + rdx*8]
    cmp word [rax], '--'
    jne .arg_nxt
    cmp byte [rax + 2], 'b'
    jne .chk_s
    mov dword [cli_boost], 1
    jmp .arg_nxt
.chk_s:
    cmp byte [rax + 2], 's'
    jne .arg_nxt
    mov dword [cli_shutdn], 1
.arg_nxt:
    inc rdx
    jmp .arg_lp
.alloc:
    ; Allocate 12 MiB anonymous RAM for A/B/C matrices (4 MiB each)
    mov eax, SYS_MMAP
    xor edi, edi
    mov esi, 0x00C00000
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_PRIVATE or MAP_ANONYMOUS
    mov r8, -1
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .e2
    mov qword [bo_vram + BO_CPU_PTR], rax
    ; Connect to fermi-daemon over AF_UNIX
    mov eax, SYS_SOCKET
    mov edi, AF_UNIX
    mov esi, SOCK_STREAM
    xor edx, edx
    syscall
    test rax, rax
    js .e3
    mov dword [cli_fd], eax
    lea rdi, [cli_addr]
    mov rsi, r12
    call sock_fill_un
    mov edx, eax
    mov eax, SYS_CONNECT
    mov edi, dword [cli_fd]
    lea rsi, [cli_addr]
    syscall
    test rax, rax
    js .e3
    ; 1. Query server info
    mov esi, FIPC_OP_INFO
    call cli_req_zero
    call cli_rpc_simple
    test eax, eax
    jnz .e4
    mov rax, qword [cli_rep + FREP_Q0]
    mov qword [cli_heap_va], rax
    ; 2. Optional VBIOS Turbo Boost (1575 MHz)
    cmp dword [cli_boost], 0
    je .show_hdr
    mov esi, FIPC_OP_BOOST
    call cli_req_zero
    mov dword [cli_req + FREQ_A0], 1
    call cli_rpc_simple
    test eax, eax
    jnz .e31
.show_hdr:
    lea rdi, [s_hdr]
    call io_puts
    lea rdi, [s_info]
    call io_puts
    mov edi, dword [cli_heap_va]
    call io_put_hex32
    lea rdi, [s_mhz]
    call io_puts
    mov edi, dword [cli_rep + FREP_MHZ]
    call io_put_u64
    lea rdi, [s_therm]
    call io_puts
    mov edi, dword [cli_rep + FREP_THERM]
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts
    ; 3. Upload 3 sm_21 SASS kernels dynamically over IPC
    mov edi, CODE_OFF_HELLO
    lea rsi, [k_hello_start]
    mov edx, k_hello_end - k_hello_start
    call cli_upload_code
    test eax, eax
    jnz .e5
    mov edi, CODE_OFF_SG4X4
    lea rsi, [k_sg4x4_start]
    mov edx, k_sg4x4_end - k_sg4x4_start
    call cli_upload_code
    test eax, eax
    jnz .e5
    mov edi, CODE_OFF_DGEMM
    lea rsi, [k_dgemm_start]
    mov edx, k_dgemm_end - k_dgemm_start
    call cli_upload_code
    test eax, eax
    jnz .e5
    ; 4. Run full IPC showcase: Hello32 + 4 MiB M2MF DMA + 512 & 1024 SGEMM + DGEMM
    call cli_bench_hello_ipc
    test eax, eax
    jnz .die_eax
    call cli_bench_dma_4m
    test eax, eax
    jnz .die_eax
    mov edi, 512
    lea rsi, [s_4512]
    call cli_bench_sg4x4
    test eax, eax
    jnz .die_eax
    mov edi, 1024
    lea rsi, [s_41024]
    call cli_bench_sg4x4
    test eax, eax
    jnz .die_eax
    call cli_bench_dgemm128
    test eax, eax
    jnz .die_eax
    ; 5. Restore safe idle & optional daemon shutdown
    cmp dword [cli_boost], 0
    je .chk_sd
    mov esi, FIPC_OP_BOOST
    call cli_req_zero
    call cli_rpc_simple
.chk_sd:
    cmp dword [cli_shutdn], 0
    je .exit_ok
    mov esi, FIPC_OP_SHUTDN
    call cli_req_zero
    call cli_rpc_simple
.exit_ok:
    mov eax, SYS_CLOSE
    mov edi, dword [cli_fd]
    syscall
    mov eax, SYS_EXIT
    xor edi, edi
    syscall
.e1:  mov eax, 1
      jmp .die_eax
.e2:  mov eax, 2
      jmp .die_eax
.e3:  mov eax, 3
      jmp .die_eax
.e4:  mov eax, 4
      jmp .die_eax
.e5:  mov eax, 5
      jmp .die_eax
.e31: mov eax, 31
.die_eax:
    push rax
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

include 'fermi_client_data.inc'

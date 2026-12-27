; =============================================================================
; fermi_daemon_v51.inc - v5.1 signalfd4 (SIGTERM/SIGINT) & Daemon Identity RPCs
; =============================================================================

; fd_sig_init() - block SIGPIPE/SIGINT/SIGTERM & arm non-blocking signalfd4
fd_sig_init:
    sub rsp, 24
    mov qword [rsp + 0], 0x5002              ; SIGINT(2) | SIGPIPE(13) | SIGTERM(15)
    mov eax, SYS_RT_SIGPROCMASK
    mov edi, SIG_BLOCK
    lea rsi, [rsp + 0]
    xor edx, edx
    mov r10d, 8
    syscall
    mov qword [rsp + 8], 0x4002              ; SIGINT(2) | SIGTERM(15)
    mov eax, SYS_SIGNALFD4
    mov edi, -1
    lea rsi, [rsp + 8]
    mov edx, 8
    mov r10d, SFD_NONBLOCK or SFD_CLOEXEC
    syscall
    cmp rax, 0
    jl .no_sfd
    mov dword [fd_sig_fd], eax
    jmp .done
.no_sfd:
    mov dword [fd_sig_fd], -1
.done:
    add rsp, 24
    ret

; fd_op_reset_chan() - FIPC_OP_RESET_CHAN (24)
fd_op_reset_chan:
    call fd_recover_channel
    mov esi, eax
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    mov rax, qword [fd_stat_resets]
    mov qword [ipc_rep + FREP_Q0], rax
    mov eax, dword [fd_last_pgraph_st]
    shl rax, 32
    mov edx, dword [fd_last_pfifo_intr]
    or rax, rdx
    mov qword [ipc_rep + FREP_Q1], rax
    ret

; fd_op_watchdog_test() - FIPC_OP_WATCHDOG_TEST (25)
fd_op_watchdog_test:
    call fd_recover_channel
    mov esi, eax
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], 1
    mov rax, qword [fd_stat_resets]
    mov qword [ipc_rep + FREP_Q0], rax
    ret

; fd_op_daemon_id() - FIPC_OP_DAEMON_ID (26): PID, ABI v5.1, watchdog resets
fd_op_daemon_id:
    mov eax, SYS_GETPID
    syscall
    push rax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop rdx
    mov dword [ipc_rep + FREP_AUX], FIPC_ABI_V51
    mov rax, FIPC_ABI_V51
    shl rax, 32
    mov edx, edx
    or rax, rdx
    mov qword [ipc_rep + FREP_Q0], rax       ; (abi_v51 << 32) | pid
    mov rax, qword [fd_stat_resets]
    mov qword [ipc_rep + FREP_Q1], rax       ; watchdog channel reset count
    ret

; fd_bind_sock2() - optional dual-socket listener (--xdg-sock $XDG_RUNTIME_DIR/fermi_drv.sock)
fd_bind_sock2:
    mov rax, qword [sock2_path_ptr]
    test rax, rax
    jz .done
    mov eax, SYS_UNLINK
    mov rdi, qword [sock2_path_ptr]
    syscall
    mov eax, SYS_SOCKET
    mov edi, AF_UNIX
    mov esi, SOCK_STREAM
    xor edx, edx
    syscall
    test rax, rax
    js .done
    mov dword [srv_fd2], eax
    lea rdi, [srv_addr]
    mov rsi, qword [sock2_path_ptr]
    call sock_fill_un
    mov edx, eax
    mov eax, SYS_BIND
    mov edi, dword [srv_fd2]
    lea rsi, [srv_addr]
    syscall
    test rax, rax
    js .cl_fail
    mov eax, SYS_LISTEN
    mov edi, dword [srv_fd2]
    mov esi, 8
    syscall
    test rax, rax
    jns .done
.cl_fail:
    mov eax, SYS_CLOSE
    mov edi, dword [srv_fd2]
    syscall
    mov dword [srv_fd2], -1
.done:
    ret

; fd_close_sock2() - close & unlink optional secondary socket
fd_close_sock2:
    cmp dword [srv_fd2], 0
    jl .done
    mov eax, SYS_CLOSE
    mov edi, dword [srv_fd2]
    syscall
    mov dword [srv_fd2], -1
    mov rdi, qword [sock2_path_ptr]
    test rdi, rdi
    jz .done
    mov eax, SYS_UNLINK
    syscall
.done:
    ret

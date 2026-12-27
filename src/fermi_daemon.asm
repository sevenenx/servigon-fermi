; =============================================================================
; fermi_daemon.asm - Persistent Ring-3 GF108M GPU Compute & DMA Server
; Usage: fermi-daemon <bar0_path> <bar1_wc_path> <unix_sock_path> [--live]
;   Zero libc, zero RWX, zero nouveau, zero sudo! Microkernel-identical server!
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
include 'fermi_3d_regs.inc'
include 'fermi_compute.inc'
include 'fermi_pfifo_hw.inc'
include 'fermi_pfifo.inc'
include 'fermi_bar1.inc'
include 'fermi_falcon.inc'
include 'fermi_pgraph.inc'
include 'fermi_clk.inc'
include 'fermi_ipc.inc'
include 'fermi_daemon_rt.inc'
include 'fermi_daemon_ring.inc'
include 'fermi_daemon_init.inc'
include 'fermi_daemon_parse.inc'
include 'fermi_daemon_exec.inc'
include 'fermi_daemon_async.inc'
include 'fermi_daemon_push3d.inc'
include 'fermi_daemon_push3d_async.inc'
include 'fermi_daemon_alloc.inc'
include 'fermi_daemon_disp.inc'
include 'fermi_daemon_gtt.inc'
include 'fermi_daemon_gtt_ops.inc'
include 'fermi_daemon_msi.inc'
include 'fermi_daemon_heal.inc'
include 'fermi_daemon_shm.inc'
include 'fermi_daemon_alloc_ext.inc'
include 'fermi_daemon_ops.inc'
include 'fermi_daemon_poll.inc'

_start:
    cmp qword [rsp], 4
    jb .e1
    mov rdi, [rsp + 16]                      ; argv[1] = bar0
    mov rsi, [rsp + 24]                      ; argv[2] = bar1_wc
    mov rax, [rsp + 32]                      ; argv[3] = sock_path
    mov qword [sock_path_ptr], rax
    xor edx, edx
    mov rcx, 4
.argv_lp:
    cmp rcx, qword [rsp]
    jae .init
    mov rax, [rsp + 8 + rcx*8]
    cmp word [rax], '--'
    jne .argv_nx
    cmp byte [rax + 2], 'l'
    jne .chk_io
    mov edx, 1
    jmp .argv_nx
.chk_io: cmp byte [rax + 2], 'i'
    jne .chk_xdg
    mov dword [fd_init_only], 1
    jmp .argv_nx
.chk_xdg: cmp byte [rax + 2], 'x'
    jne .argv_nx
    lea r8, [rcx + 1]
    cmp r8, qword [rsp]
    jae .argv_nx
    inc rcx
    mov rax, [rsp + 8 + rcx*8]
    mov qword [sock2_path_ptr], rax
.argv_nx: inc rcx
    jmp .argv_lp
.init: call fd_init_hw
    test eax, eax
    jnz .die_eax
    cmp dword [fd_init_only], 0
    je .live_srv
    lea rdi, [bar1_ctx]
    call hal_bar1_close
    lea rdi, [hal_ctx]
    call hal_bar0_close
    mov eax, SYS_EXIT
    xor edi, edi
    syscall
.live_srv: test r15d, r15d
    jz .no_auto_pm
    mov dword [fd_pm_auto], 1                ; auto PowerMizer in live daemon mode
.no_auto_pm:
    ; Create & listen on AF_UNIX control socket
    mov eax, SYS_UNLINK
    mov rdi, qword [sock_path_ptr]
    syscall
    mov eax, SYS_SOCKET
    mov edi, AF_UNIX
    mov esi, SOCK_STREAM
    xor edx, edx
    syscall
    test rax, rax
    js .e4
    mov dword [srv_fd], eax
    lea rdi, [srv_addr]
    mov rsi, qword [sock_path_ptr]
    call sock_fill_un
    mov edx, eax
    mov eax, SYS_BIND
    mov edi, dword [srv_fd]
    lea rsi, [srv_addr]
    syscall
    test rax, rax
    js .e4
    mov eax, SYS_LISTEN
    mov edi, dword [srv_fd]
    mov esi, 8
    syscall
    test rax, rax
    js .e4
    lea rdi, [s_ready]
    call io_puts
    mov rdi, qword [sock_path_ptr]
    call io_puts
    lea rdi, [s_nl]
    call io_puts
    call fd_sig_init
    call fd_shm_init
    call fd_bind_sock2                       ; optional --xdg-sock dual listener
    call fd_poll_loop
.shutdown:
    call fd_close_sock2
    cmp dword [fd_ring_efd], 0
    jl .no_efd
    mov eax, SYS_CLOSE
    mov edi, dword [fd_ring_efd]
    syscall
    mov dword [fd_ring_efd], -1
.no_efd:
    cmp dword [fd_sig_fd], 0
    jl .no_sfd
    mov eax, SYS_CLOSE
    mov edi, dword [fd_sig_fd]
    syscall
    mov dword [fd_sig_fd], -1
.no_sfd:
    test r15d, r15d
    jz .no_rest
    lea rdi, [hal_ctx]
    call pfifo_reset_hw                      ; cleanly unbind Ch0 + quiesce PGRAPH before idle!
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_enter_deep_idle                 ; park GF108M at 17 MHz / 0.8375 V on exit!
.no_rest:
    cmp dword [fd_bridge_fd], 0
    jl .no_br
    mov eax, SYS_CLOSE
    mov edi, dword [fd_bridge_fd]
    syscall
    mov dword [fd_bridge_fd], -1
.no_br:
    mov eax, SYS_CLOSE
    mov edi, dword [srv_fd]
    syscall
    mov eax, SYS_UNLINK
    mov rdi, qword [sock_path_ptr]
    syscall
    lea rdi, [bar1_ctx]
    call hal_bar1_close
    lea rdi, [hal_ctx]
    call hal_bar0_close
    lea rdi, [s_exit]
    call io_puts
    mov eax, SYS_EXIT
    xor edi, edi
    syscall
.e1:  mov eax, 1
      jmp .die_eax
.e4:  mov eax, 4
.die_eax:
    push rax
    lea rdi, [s_err]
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

include 'fermi_daemon_data.inc'

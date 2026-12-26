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
    cmp qword [rsp], 5
    jb .init
    mov rax, [rsp + 40]
    cmp word [rax], '--'
    jne .init
    cmp byte [rax + 2], 'l'
    jne .init
    mov edx, 1
.init:
    call fd_init_hw
    test eax, eax
    jnz .die_eax
    test r15d, r15d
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
    call fd_poll_loop
.shutdown:
    test r15d, r15d
    jz .no_rest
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

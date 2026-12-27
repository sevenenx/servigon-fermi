; =============================================================================
; fermi_daemon_poll.inc - Multi-Client Non-Blocking SYS_POLL Event Multiplexer
; Supports up to 16 simultaneous unprivileged apps sharing the GF108M GPU!
; =============================================================================

fd_poll_loop:
    push rbx
    push r12
    mov eax, dword [srv_fd]
    mov dword [poll_fds + 0], eax
    mov word [poll_fds + 4], POLLIN
    mov word [poll_fds + 6], 0
    mov ecx, 1
.init_lp:
    cmp ecx, 17
    jae .init_sig
    mov dword [poll_fds + rcx*8], -1
    mov word [poll_fds + rcx*8 + 4], POLLIN
    mov word [poll_fds + rcx*8 + 6], 0
    inc ecx
    jmp .init_lp
.init_sig:
    mov eax, dword [fd_sig_fd]               ; slot 17 = signalfd4 (SIGINT/SIGTERM)
    mov dword [poll_fds + 17*8], eax
    mov word [poll_fds + 17*8 + 4], POLLIN
    mov word [poll_fds + 17*8 + 6], 0
    mov eax, dword [fd_ring_efd]             ; slot 18 = eventfd2 (SHM doorbell)
    mov dword [poll_fds + 18*8], eax
    mov word [poll_fds + 18*8 + 4], POLLIN
    mov word [poll_fds + 18*8 + 6], 0
    mov eax, dword [srv_fd2]                 ; slot 19 = optional XDG dual socket
    mov dword [poll_fds + 19*8], eax
    mov word [poll_fds + 19*8 + 4], POLLIN
    mov word [poll_fds + 19*8 + 6], 0
.loop:
    cmp dword [fd_shm_active], 0
    je .prep_poll
    xor edi, edi
    call fd_shm_set_sleep                    ; awake: fast zero-syscall burst!
    mov r12d, 1024
.shm_spin:
    call fd_shm_drain_all
    test eax, eax
    jz .shm_pause
    mov r12d, 1024                           ; reset spin window while burst active!
    jmp .shm_spin
.shm_pause:
    pause
    dec r12d
    jnz .shm_spin
    mov edi, 1
    call fd_shm_set_sleep                    ; sleep: Dekker mfence + final check!
    call fd_shm_drain_all
    test eax, eax
    jnz .loop
.prep_poll:
    mov edx, -1
    cmp dword [fd_pm_auto], 0
    je .do_poll
    cmp dword [clk_boost_active], 0
    jne .pm_tick
    cmp dword [clk_low_idle], 0
    jne .do_poll                             ; already at 17 MHz DEEP_IDLE -> 0% poll CPU!
.pm_tick:
    mov edx, 500                             ; 500 ms PowerMizer idle tick
.do_poll:
    mov eax, SYS_POLL
    lea rdi, [poll_fds]
    mov esi, 20
    syscall
    cmp rax, -4                              ; EINTR
    je .loop
    test rax, rax
    js .done
    jnz .has_ev
    call fd_pm_on_tick
    jmp .loop
.has_ev:
    test word [poll_fds + 17*8 + 6], POLLIN
    jz .chk_efd
    mov eax, SYS_READ
    mov edi, dword [fd_sig_fd]
    lea rsi, [sig_info_buf]
    mov edx, 128
    syscall
    test rax, rax
    js .chk_efd
    call fd_drain_sync                       ; clean < 5 ms SIGTERM/SIGINT shutdown!
    jmp .done
.chk_efd:
    test word [poll_fds + 18*8 + 6], POLLIN
    jz .chk_accept
    mov eax, SYS_READ
    mov edi, dword [fd_ring_efd]
    lea rsi, [efd_tmp]
    mov edx, 8
    syscall
    test rax, rax
    js .chk_accept
    call fd_shm_drain_all
.chk_accept:
    test word [poll_fds + 6], POLLIN
    jz .chk_accept2
    mov edi, dword [srv_fd]
    call fd_accept_one
.chk_accept2:
    test word [poll_fds + 19*8 + 6], POLLIN
    jz .chk_clients
    mov edi, dword [srv_fd2]
    call fd_accept_one
.chk_clients:
    mov ebx, 1
.cli_lp:
    cmp ebx, 17
    jae .loop
    mov edi, dword [poll_fds + rbx*8]
    cmp edi, -1
    je .next_cli
    movzx eax, word [poll_fds + rbx*8 + 6]
    test eax, eax
    jz .next_cli
    mov dword [fd_cur_cid], ebx
    call fd_handle_req
    test eax, eax
    jz .next_cli
    push rax
    call fd_drain_sync
    mov edi, ebx
    call fd_free_client                      ; auto-reap VRAM & code on EOF/crash!
    mov eax, SYS_CLOSE
    mov edi, dword [poll_fds + rbx*8]
    syscall
    mov dword [poll_fds + rbx*8], -1
    pop rax
    cmp eax, 1
    je .done
.next_cli:
    inc ebx
    jmp .cli_lp
.done:
    mov ebx, 1
.close_all:
    cmp ebx, 17
    jae .ret
    mov edi, dword [poll_fds + rbx*8]
    cmp edi, -1
    je .ca_nxt
    mov eax, SYS_CLOSE
    syscall
    mov dword [poll_fds + rbx*8], -1
.ca_nxt:
    inc ebx
    jmp .close_all
.ret:
    pop r12
    pop rbx
    ret

; fd_accept_one(edi=listen_fd) - accepts client into slots 1..16
fd_accept_one:
    mov eax, SYS_ACCEPT
    xor esi, esi
    xor edx, edx
    syscall
    test rax, rax
    js .out
    mov r8d, eax
    mov ecx, 1
.find:
    cmp ecx, 17
    jae .drop
    cmp dword [poll_fds + rcx*8], -1
    je .put
    inc ecx
    jmp .find
.put:
    mov dword [poll_fds + rcx*8], r8d
    mov word [poll_fds + rcx*8 + 4], POLLIN
    mov word [poll_fds + rcx*8 + 6], 0
    ret
.drop:
    mov eax, SYS_CLOSE
    mov edi, r8d
    syscall
.out:
    ret

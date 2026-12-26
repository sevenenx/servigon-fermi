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
    jae .loop
    mov dword [poll_fds + rcx*8], -1
    mov word [poll_fds + rcx*8 + 4], POLLIN
    mov word [poll_fds + rcx*8 + 6], 0
    inc ecx
    jmp .init_lp
.loop:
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
    mov esi, 17
    syscall
    cmp rax, -4                              ; EINTR
    je .loop
    test rax, rax
    js .done
    jnz .has_ev
    call fd_pm_on_tick
    jmp .loop
.has_ev:
    test word [poll_fds + 6], POLLIN
    jz .chk_clients
    mov eax, SYS_ACCEPT
    mov edi, dword [srv_fd]
    xor esi, esi
    xor edx, edx
    syscall
    test rax, rax
    js .chk_clients
    mov r12d, eax
    mov ecx, 1
.find_slot:
    cmp ecx, 17
    jae .drop_cli
    cmp dword [poll_fds + rcx*8], -1
    je .put_slot
    inc ecx
    jmp .find_slot
.put_slot:
    mov dword [poll_fds + rcx*8], r12d
    mov word [poll_fds + rcx*8 + 4], POLLIN
    mov word [poll_fds + rcx*8 + 6], 0
    jmp .chk_clients
.drop_cli:
    mov eax, SYS_CLOSE
    mov edi, r12d
    syscall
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

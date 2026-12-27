; =============================================================================
; fermi_daemon_shm.inc - v5.1 Lockless 256 KiB memfd SHM Command Ring
; Zero socket syscalls per draw/launch/DMA when active; 0% CPU via eventfd idle!
; =============================================================================

; fd_shm_init() - create shared eventfd2 for sleeping-daemon SHM wakeup
fd_shm_init:
    mov eax, SYS_EVENTFD2
    xor edi, edi
    mov esi, EFD_NONBLOCK or EFD_CLOEXEC
    syscall
    cmp rax, 0
    jl .fail
    mov dword [fd_ring_efd], eax
    ret
.fail:
    mov dword [fd_ring_efd], -1
    ret

; fd_read_payload(edi=fd_or_neg2, rsi=dst, rdx=len) -> rax (0=ok, -1=eof/err)
fd_read_payload:
    cmp edi, -2
    jne sock_read_all
    cmp rdx, qword [fd_shm_rd_rem]
    ja .bad
    push rsi
    mov rdi, rsi
    mov rsi, qword [fd_shm_rd_ptr]
    mov rcx, rdx
    shr rcx, 3
    rep movsq
    mov rcx, rdx
    and ecx, 7
    rep movsb
    mov qword [fd_shm_rd_ptr], rsi
    sub qword [fd_shm_rd_rem], rdx
    pop rsi
    xor eax, eax
    ret
.bad:
    mov rax, -1
    ret

; fd_send_rep_2fds(edi=cli_fd, esi=fd0, edx=fd1) -> rax
fd_send_rep_2fds:
    push rbx
    sub rsp, 112
    lea rax, [ipc_rep]
    mov qword [rsp + 0], rax
    mov qword [rsp + 8], FREP_SIZE
    xor eax, eax
    mov qword [rsp + 16], rax
    mov qword [rsp + 24], rax
    lea rax, [rsp + 0]
    mov qword [rsp + 32], rax
    mov qword [rsp + 40], 1
    lea rax, [rsp + 72]
    mov qword [rsp + 48], rax
    mov qword [rsp + 56], 24                 ; CMSG_SPACE(8) = 24
    mov qword [rsp + 64], 0
    mov qword [rsp + 72], 24                 ; CMSG_LEN(8) = 24
    mov dword [rsp + 80], 1                  ; SOL_SOCKET
    mov dword [rsp + 84], 1                  ; SCM_RIGHTS
    mov dword [rsp + 88], esi                ; fd0 = memfd
    mov dword [rsp + 92], edx                ; fd1 = ring_efd
    mov eax, SYS_SENDMSG
    lea rsi, [rsp + 16]
    xor edx, edx
    syscall
    add rsp, 112
    pop rbx
    ret

; fd_shm_free_client(edi=cid) - unmap client SHM ring on disconnect / SIGKILL
fd_shm_free_client:
    cmp edi, 1
    jb .done
    cmp edi, 16
    ja .done
    mov ecx, edi
    mov rax, qword [fd_shm_tab + rcx*8]
    test rax, rax
    jz .done
    mov qword [fd_shm_tab + rcx*8], 0
    dec dword [fd_shm_active]
    mov rdi, rax
    mov esi, FSHM_SIZE
    mov eax, SYS_MUNMAP
    syscall
    test rax, rax
    js .done
.done:
    ret

; fd_op_shm_ring(edi=cli_fd) -> eax (3=reply_sent, 0=err_rep, -1=eof)
fd_op_shm_ring:
    push rbx
    push r12
    push r13
    mov ebx, edi                             ; cli_fd
    cmp dword [fd_ring_efd], 0
    jl .nodev
    mov edi, dword [fd_cur_cid]
    call fd_shm_free_client
    mov eax, SYS_MEMFD_CREATE
    lea rdi, [s_shm_name]
    mov esi, MFD_CLOEXEC
    syscall
    test rax, rax
    js .oom
    mov r12d, eax                            ; memfd
    mov eax, SYS_FTRUNCATE
    mov edi, r12d
    mov esi, FSHM_SIZE
    syscall
    test rax, rax
    js .cl_oom
    mov eax, SYS_MMAP
    xor edi, edi
    mov esi, FSHM_SIZE
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_SHARED
    mov r8d, r12d
    xor r9d, r9d
    syscall
    cmp rax, -4096
    ja .cl_oom
    mov r13, rax                             ; shm_ptr
    mov rdi, r13
    xor eax, eax
    mov ecx, 32
    rep stosq                                ; zero 256B header
    mov dword [r13], FSHM_MAGIC
    mov eax, dword [fd_cur_cid]
    mov qword [fd_shm_tab + rax*8], r13
    inc dword [fd_shm_active]
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], FIPC_ABI_V51
    mov qword [ipc_rep + FREP_Q0], FSHM_SIZE
    mov edi, ebx
    mov esi, r12d
    mov edx, dword [fd_ring_efd]
    call fd_send_rep_2fds
    push rax
    mov eax, SYS_CLOSE
    mov edi, r12d
    syscall
    pop rax
    test rax, rax
    js .eof
    mov eax, 3
    jmp .out
.cl_oom:
    mov eax, SYS_CLOSE
    mov edi, r12d
    syscall
.oom:   mov esi, -12
        jmp .err
.nodev: mov esi, -19
.err:
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.eof:
    mov eax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

; fd_shm_set_sleep(edi=0|1) - mark all active SHM rings sleeping/awake
fd_shm_set_sleep:
    mov ecx, 1
.lp:
    cmp ecx, 17
    jae .bar
    mov rax, qword [fd_shm_tab + rcx*8]
    test rax, rax
    jz .nxt
    mov dword [rax + FSHM_SRV_SLEEP], edi
.nxt:
    inc ecx
    jmp .lp
.bar:
    mfence
    ret

include 'fermi_daemon_shm_drain.inc'

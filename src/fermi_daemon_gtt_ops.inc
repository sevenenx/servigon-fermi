; =============================================================================
; fermi_daemon_gtt_ops.inc - GTT Alloc/Free/Bridge-Info IPC & SCM_RIGHTS Sender
; =============================================================================

; fd_send_rep_fd(edi=cli_fd, esi=send_fd) -> rax (>=0 ok, <0 err)
fd_send_rep_fd:
    push rbx
    sub rsp, 112                             ; [0]=iov(16), [16]=msghdr(56), [72]=cmsg(24)
    lea rax, [ipc_rep]
    mov qword [rsp + 0], rax
    mov qword [rsp + 8], FREP_SIZE
    xor eax, eax
    mov qword [rsp + 16], rax                ; msg_name
    mov qword [rsp + 24], rax                ; msg_namelen
    lea rax, [rsp + 0]
    mov qword [rsp + 32], rax                ; msg_iov
    mov qword [rsp + 40], 1                  ; msg_iovlen
    lea rax, [rsp + 72]
    mov qword [rsp + 48], rax                ; msg_control
    mov qword [rsp + 56], 24                 ; msg_controllen = CMSG_SPACE(4)
    mov qword [rsp + 64], 0                  ; msg_flags
    mov qword [rsp + 72], 20                 ; cmsg_len = CMSG_LEN(4)
    mov dword [rsp + 80], 1                  ; SOL_SOCKET
    mov dword [rsp + 84], 1                  ; SCM_RIGHTS
    mov dword [rsp + 88], esi                ; dmabuf_fd
    mov dword [rsp + 92], 0
    mov eax, SYS_SENDMSG
    lea rsi, [rsp + 16]
    xor edx, edx
    syscall
    add rsp, 112
    pop rbx
    ret

; fd_op_gtt_alloc(edi=cli_fd) -> eax (3=reply_sent, 0=err_rep_ready, -1=eof)
fd_op_gtt_alloc:
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                             ; cli_fd
    cmp dword [fd_bridge_fd], 0
    jl .nodev
    mov eax, dword [ipc_req + FREQ_A0]       ; requested bytes
    test eax, eax
    jz .inval
    add rax, 4095
    and rax, -4096
    cmp rax, 0x08000000                      ; <= 128 MiB per alloc
    ja .inval
    mov r12, rax                             ; aligned size
    mov rdi, r12
    call fd_gtt_find_va
    cmp rax, -1
    je .oom
    mov r13, rax                             ; gpu_va
    ; Find free table slot
    lea r14, [fd_gtt_tab]
    xor ecx, ecx
.sl_lp:
    cmp ecx, FD_GTT_MAX
    jae .oom
    cmp dword [r14 + 20], 0
    je .sl_ok
    add r14, FD_GTT_ENT
    inc ecx
    jmp .sl_lp
.sl_ok:
    mov qword [gtt_io_buf + 0], r12          ; size
    mov qword [gtt_io_buf + 8], 0            ; flags=0, handle=0
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_ALLOC_DMA
    lea rdx, [gtt_io_buf]
    syscall
    test rax, rax
    js .oom
    mov eax, dword [gtt_io_buf + 12]         ; handle
    mov dword [r14 + 16], eax
    mov ecx, dword [gtt_io_buf + 16]         ; n_pages
    ; Fetch all 40-bit DMA addresses into ipc_chunk (up to 32768 pages = 128 MiB)
    mov dword [gtt_io_buf + 0], eax          ; handle
    mov dword [gtt_io_buf + 4], 0            ; start_page
    mov dword [gtt_io_buf + 8], ecx          ; count
    mov dword [gtt_io_buf + 12], 0
    lea rax, [ipc_chunk]
    mov qword [gtt_io_buf + 16], rax
    push rcx
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_GET_PAGES
    lea rdx, [gtt_io_buf]
    syscall
    pop rcx
    test rax, rax
    js .free_err
    mov rdi, r13
    lea rsi, [ipc_chunk]
    mov edx, ecx
    call fd_gtt_set_ptes
    ; Export dma-buf fd
    mov eax, dword [r14 + 16]
    mov dword [gtt_io_buf + 0], eax          ; handle
    mov dword [gtt_io_buf + 4], 0            ; flags
    mov dword [gtt_io_buf + 8], -1
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_EXPORT_DMABUF
    lea rdx, [gtt_io_buf]
    syscall
    test rax, rax
    js .unmap_err
    mov ecx, dword [gtt_io_buf + 8]          ; dmabuf_fd
    push rcx
    mov qword [r14 + 0], r13
    mov qword [r14 + 8], r12
    mov eax, dword [fd_cur_cid]
    mov dword [r14 + 20], eax
    add qword [fd_gtt_used], r12
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [r14 + 16]
    mov dword [ipc_rep + FREP_AUX], eax
    mov qword [ipc_rep + FREP_Q0], r13
    mov qword [ipc_rep + FREP_Q1], r12
    pop rsi                                  ; dmabuf_fd
    push rsi
    mov edi, ebx
    call fd_send_rep_fd
    pop rdi                                  ; close daemon copy of dmabuf_fd
    push rax
    mov eax, SYS_CLOSE
    syscall
    pop rax
    test rax, rax
    js .eof
    mov eax, 3                               ; reply ALREADY sent via sendmsg
    jmp .out
.unmap_err:
    mov rdi, r13
    xor esi, esi
    mov rdx, r12
    shr rdx, 12
    call fd_gtt_set_ptes
.free_err:
    mov eax, dword [r14 + 16]
    mov dword [gtt_io_buf + 0], eax
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_FREE_DMA
    lea rdx, [gtt_io_buf]
    syscall
.oom:   mov esi, -12
        jmp .err_rep
.nodev: mov esi, -19
        jmp .err_rep
.inval: mov esi, -22
.err_rep:
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.eof:
    mov eax, -1
.out:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; fd_gtt_release_slot(rdi=slot_ptr)
fd_gtt_release_slot:
    push rbx
    mov rbx, rdi
    call fd_drain_sync
    mov rdi, qword [rbx + 0]
    xor esi, esi
    mov rdx, qword [rbx + 8]
    shr rdx, 12
    call fd_gtt_set_ptes
    mov eax, dword [rbx + 16]
    mov dword [gtt_io_buf + 0], eax
    mov dword [gtt_io_buf + 4], 0
    mov eax, SYS_IOCTL
    mov edi, dword [fd_bridge_fd]
    mov esi, FERMI_IOC_FREE_DMA
    lea rdx, [gtt_io_buf]
    syscall
    mov rax, qword [rbx + 8]
    sub qword [fd_gtt_used], rax
    mov dword [rbx + 20], 0
    pop rbx
    ret

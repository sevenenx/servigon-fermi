; =============================================================================
; fermi_daemon_ops.inc - IPC Request Dispatch for fermi-daemon
; =============================================================================

include 'fermi_daemon_vram.inc'

; fd_handle_req(edi=client_fd) -> eax (0=continue, 1=shutdown, -1=eof/err)
fd_handle_req:
    push rbx
    mov ebx, edi
    lea rsi, [ipc_req]
    mov edx, FREQ_SIZE
    call sock_read_all
    test rax, rax
    js .req_eof
    mov edi, ebx
    pop rbx
    jmp fd_dispatch_req_inner
.req_eof:
    mov eax, -1
    pop rbx
    ret

fd_dispatch_req_inner:
    push rbx
    mov ebx, edi
    cmp dword [ipc_req + FREQ_MAGIC], FIPC_MAGIC
    jne .bad_req
    mov eax, dword [ipc_req + FREQ_OP]
    mov edx, eax
    shr edx, 31
    mov dword [fd_cur_noreply], edx
    and eax, 0x7FFFFFFF
    cmp eax, FIPC_OP_INFO
    je .op_info
    cmp eax, FIPC_OP_WR_VRAM
    je .op_wr
    cmp eax, FIPC_OP_RD_VRAM
    je .op_rd
    cmp eax, FIPC_OP_UP_CODE
    je .op_code
    cmp eax, FIPC_OP_DMA_CPY
    je .op_dma
    cmp eax, FIPC_OP_LAUNCH
    je .op_launch
    cmp eax, FIPC_OP_BOOST
    je .op_boost
    cmp eax, FIPC_OP_LAUNCH_ASYNC
    je .op_la_async
    cmp eax, FIPC_OP_DMA_ASYNC
    je .op_dma_async
    cmp eax, FIPC_OP_SYNC
    je .op_sync
    cmp eax, FIPC_OP_STATS
    je .op_stats
    cmp eax, FIPC_OP_PUSH_RAW
    je .op_push_raw
    cmp eax, FIPC_OP_PUSH_RAW_ASYNC
    je .op_push_raw_async
    cmp eax, FIPC_OP_SHUTDN
    je .op_shutdn
    mov edi, ebx
    call fd_dispatch_ext
    test eax, eax
    jz .send_rep
    js .eof
    cmp eax, 3
    je .ok_cont
.bad_req:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    jmp .send_rep

.op_info:
    mov edi, 1
    call fd_read_therm_cached
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [clk_boost_active]
    mov dword [ipc_rep + FREP_AUX], eax
    mov qword [ipc_rep + FREP_Q0], FD_VA_HEAP
    mov qword [ipc_rep + FREP_Q1], FD_HEAP_BYTES
    jmp .send_rep
.op_wr:
    mov edi, ebx
    call fd_op_wr_vram
    test eax, eax
    js .eof
    jmp .send_rep
.op_rd:
    mov edi, ebx
    call fd_op_rd_vram
    test eax, eax
    js .eof
    jz .ok_cont
    jmp .send_rep
.op_code:
    mov edi, ebx
    call fd_op_up_code
    test eax, eax
    js .eof
    jmp .send_rep
.op_dma:   call fd_exec_dma
           jmp .send_rep
.op_launch: mov edi, ebx
           call fd_exec_launch
.chk_eof99: cmp eax, -99
           je .eof
           jmp .send_rep
.op_boost:
    call fd_drain_sync
    mov eax, dword [ipc_req + FREQ_A0]
    cmp eax, 2
    je .b_auto
    mov dword [fd_pm_auto], 0
    lea rdi, [hal_ctx]
    mov esi, r15d
    cmp eax, 3
    je .b_deep
    test eax, eax
    je .b_off
    call clk_boost_turbo
    push rax
    call fd_sync_msi_seen
    pop rsi
    jmp .b_rep
.b_deep:  call clk_enter_deep_idle
          xor esi, esi
          jmp .b_rep
.b_auto:  mov dword [fd_pm_auto], 1
          call fd_check_therm_guard
          xor esi, esi
          jmp .b_rep
.b_off:   call clk_restore_safe
          call fd_sync_msi_seen
          xor esi, esi
.b_rep:   lea rdi, [ipc_rep]
          call fd_fill_rep_hdr
          jmp .send_rep
.op_la_async: mov edi, ebx
           call fd_exec_launch_async
           jmp .chk_eof99
.op_dma_async: call fd_exec_dma_async
           jmp .send_rep
.op_sync:  call fd_exec_sync
           jmp .send_rep
.op_stats:
    mov edi, 1
    call fd_read_therm_cached
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov rax, qword [fd_stat_dmas]
    mov dword [ipc_rep + FREP_AUX], eax
    mov rax, qword [fd_stat_launches]
    mov qword [ipc_rep + FREP_Q0], rax
    mov rax, qword [fd_stat_gpu_ns]
    mov qword [ipc_rep + FREP_Q1], rax
    jmp .send_rep
.op_push_raw: mov edi, ebx
           call fd_exec_push_raw
           jmp .chk_eof99
.op_push_raw_async: mov edi, ebx
           call fd_exec_push_raw_async
           jmp .chk_eof99
.op_shutdn:
    call fd_drain_sync
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov edi, ebx
    lea rsi, [ipc_rep]
    mov edx, FREP_SIZE
    call sock_write_all
    mov eax, 1
    pop rbx
    ret
.send_rep:
    cmp ebx, -2
    je .ok_cont
    cmp dword [fd_cur_noreply], 0
    jne .ok_cont
    mov edi, ebx
    lea rsi, [ipc_rep]
    mov edx, FREP_SIZE
    call sock_write_all
    test rax, rax
    js .eof
.ok_cont:
    xor eax, eax
    pop rbx
    ret
.eof:
    mov eax, -1
    pop rbx
    ret

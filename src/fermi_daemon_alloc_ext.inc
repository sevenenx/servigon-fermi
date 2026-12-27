; =============================================================================
; fermi_daemon_alloc_ext.inc - Multi-Client Code Allocator & fermi-smi Mem Info
; =============================================================================

; fd_fill_rep_hdr(rdi=rep_buf, esi=status) - populates status, therm_c, mhz
fd_fill_rep_hdr:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    mov qword [rbx + 0], 0
    mov qword [rbx + 8], 0
    mov qword [rbx + 16], 0
    mov qword [rbx + 24], 0
    mov dword [rbx + FREP_STATUS], r12d
    xor edi, edi
    call fd_read_therm_cached
    mov dword [rbx + FREP_THERM], eax
    call clk_current_mhz
    mov dword [rbx + FREP_MHZ], eax
    pop r12
    pop rbx
    ret

; fd_op_code_alloc(edi=client_fd) -> eax (0=reply_ready, -1=eof)
fd_op_code_alloc:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r13d, dword [ipc_req + FREQ_A0]      ; bytes
    test r13d, r13d
    jz .bad
    cmp r13d, FD_CODE_MAX
    ja .bad
    mov edi, ebx
    lea rsi, [ipc_chunk]
    mov rdx, r13
    call fd_read_payload
    test rax, rax
    js .eof
    call fd_drain_sync
    mov edi, FD_POOL_CODE
    mov rsi, r13
    mov edx, 256
    mov ecx, dword [fd_cur_cid]
    call fd_alloc_region
    cmp rax, -1
    je .oom
    mov r12, rax                             ; allocated code_off
    mov rdi, qword [bar1_ctx + BAR1_BASE]
    lea rdi, [rdi + FD_BAR1_CODE_OFF + r12]
    lea rsi, [ipc_chunk]
    mov rcx, r13
    shr rcx, 3
    rep movsq
    mov rcx, r13
    and ecx, 7
    rep movsb
    sfence
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], r12d
    mov qword [ipc_rep + FREP_Q0], r12
    xor eax, eax
    jmp .out
.oom:
    lea rdi, [ipc_rep]
    mov esi, -12
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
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

; fd_op_mem_info() -> populates ipc_rep for fermi-smi
; aux = (active_clients<<16) | (fd_pm_auto<<8) | clk_boost_active
; q0  = used_vram_bytes (BAR1 + Upper), q1 = 480 MiB total mapped VRAM
fd_op_mem_info:
    push rbx
    push r12
    xor r12d, r12d                           ; active_clients
    mov ecx, 1
.cnt_c:
    cmp ecx, 17
    jae .cnt_done
    cmp dword [poll_fds + rcx*8], -1
    je .cnt_n
    inc r12d
.cnt_n:
    inc ecx
    jmp .cnt_c
.cnt_done:
    xor ebx, ebx                             ; used_vram_bytes (64-bit)
    lea rdx, [fd_alloc_tab]
    xor ecx, ecx
.sum_v:
    cmp ecx, FD_ALLOC_MAX
    jae .sum_done
    cmp dword [rdx + 16], 0
    je .sum_n
    cmp dword [rdx + 20], FD_POOL_CODE
    je .sum_n
    add rbx, qword [rdx + 8]
.sum_n:
    add rdx, FD_ALLOC_ENT
    inc ecx
    jmp .sum_v
.sum_done:
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    shl r12d, 16
    mov eax, dword [fd_pm_auto]
    shl eax, 8
    or r12d, eax
    or r12d, dword [clk_boost_active]
    mov dword [ipc_rep + FREP_AUX], r12d
    mov qword [ipc_rep + FREP_Q0], rbx
    mov rax, 0x1E000000                      ; 480 MiB total mapped DDR3
    mov qword [ipc_rep + FREP_Q1], rax
    pop r12
    pop rbx
    ret

; fd_dispatch_ext(eax=op, edi=client_fd) -> eax (0=reply_ready, 3=sent, -1=eof, 2=unknown)
fd_dispatch_ext:
    cmp eax, FIPC_OP_ALLOC
    je .d_alloc
    cmp eax, FIPC_OP_FREE
    je .d_free
    cmp eax, FIPC_OP_CODE_ALLOC
    je .d_code
    cmp eax, FIPC_OP_MEM_INFO
    je .d_mem
    cmp eax, FIPC_OP_DISP_RD
    je .d_drd
    cmp eax, FIPC_OP_DISP_WR
    je .d_dwr
    cmp eax, FIPC_OP_DISP_AUX
    je .d_daux
    cmp eax, FIPC_OP_GTT_ALLOC
    je .d_galloc
    cmp eax, FIPC_OP_GTT_FREE
    je .d_gfree
    cmp eax, FIPC_OP_BRIDGE_INFO
    je .d_binfo
    cmp eax, FIPC_OP_RESET_CHAN
    je .d_rchan
    cmp eax, FIPC_OP_WATCHDOG_TEST
    je .d_wtest
    cmp eax, FIPC_OP_DAEMON_ID
    je .d_did
    cmp eax, FIPC_OP_SHM_RING
    je .d_shm
    mov eax, 2
    ret
.d_alloc:  call fd_op_alloc
           jmp .ret0
.d_free:   call fd_op_free
           jmp .ret0
.d_code:   jmp fd_op_code_alloc
.d_mem:    call fd_op_mem_info
           jmp .ret0
.d_drd:    call fd_op_disp_rd
           jmp .ret0
.d_dwr:    call fd_op_disp_wr
           jmp .ret0
.d_daux:   call fd_op_disp_aux
           jmp .ret0
.d_galloc: jmp fd_op_gtt_alloc
.d_gfree:  call fd_op_gtt_free
           jmp .ret0
.d_binfo:  call fd_op_bridge_info
           jmp .ret0
.d_rchan:  call fd_op_reset_chan
           jmp .ret0
.d_wtest:  call fd_op_watchdog_test
           jmp .ret0
.d_did:    call fd_op_daemon_id
.ret0:     xor eax, eax
           ret
.d_shm:    jmp fd_op_shm_ring

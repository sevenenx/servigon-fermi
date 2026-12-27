; =============================================================================
; fermi_daemon_push3d_async.inc - Pipelined 8-Slot 128 KiB 3D Ring Submit
; =============================================================================

; fd_exec_push_raw_async(edi=client_fd) -> eax (0=ok, -99=eof)
fd_exec_push_raw_async:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r13d, dword [ipc_req + FREQ_A0]      ; num_dwords (1..3800)
    test r13d, r13d
    jz .abad
    cmp r13d, 3800
    ja .abad
    mov edi, ebx
    lea rsi, [ipc_chunk]
    mov edx, r13d
    shl edx, 2
    call fd_read_payload
    test rax, rax
    js .aeof
    call fd_check_therm_guard
    cmp dword [fd_3d_async], 7
    jae .adrain
    cmp dword [fd_async_cnt], 200
    jb .aqueue
.adrain:
    call fd_drain_sync
    test rax, rax
    js .atmo
.aqueue:
    mov r12d, dword [fd_3d_slot]             ; slot 0..7
    mov eax, r12d
    shl eax, 14                              ; * 16384
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    lea rdi, [rbx + FD_BAR1_3DPB_OFF + rax]
    push rdi                                 ; save slot cpu base
    cmp dword [fd_async_cnt], 0
    jne .acopy
    mov eax, dword [fd_seq]
    inc eax
    mov dword [fd_seq], eax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FD_VA_TS
    mov ecx, eax
    call pb_emit_query_ts
    mov rdi, rax
.acopy:
    lea rsi, [ipc_chunk]
    mov ecx, r13d
    rep movsd
    pop rdx                                  ; slot cpu base
    sub rdi, rdx
    shr rdi, 2                               ; total dwords
    mov esi, edi
    mov eax, r12d
    shl eax, 14
    add rax, FD_VA_3D_PB
    mov rdi, rax
    xor edx, edx
    call gpfifo_make_entry
    mov ecx, dword [fd_ib_put]
    and ecx, 511
    mov qword [rbx + FD_BAR1_GP_OFF + rcx*8], rax
    sfence
    mov eax, dword [fd_ib_put]
    inc eax
    and eax, 511
    mov dword [fd_ib_put], eax
    mov dword [rbx + NV_USERD_IB_PUT], eax
    sfence
    inc r12d
    and r12d, 7
    mov dword [fd_3d_slot], r12d
    inc dword [fd_3d_async]
    inc dword [fd_async_cnt]
    inc qword [fd_stat_launches]
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov eax, dword [fd_async_cnt]
    mov dword [ipc_rep + FREP_AUX], eax
    xor eax, eax
    jmp .aout
.abad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .aout
.atmo:
    lea rdi, [ipc_rep]
    mov esi, -110
    call fd_fill_rep_hdr
    xor eax, eax
    jmp .aout
.aeof:
    mov eax, -99
.aout:
    pop r13
    pop r12
    pop rbx
    ret

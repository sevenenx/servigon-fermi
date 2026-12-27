; =============================================================================
; fermi_daemon_parse.inc - Bounds-Checked DMA & Compute Request Parsers
; =============================================================================

; fd_chk_lin_va(rdi=va, rsi=bytes) -> eax (0=ok, -1=bad)
; Allows BAR1 linear heap [0x28000000..+240M] OR Upper GPU linear [0x38000000..+192M]
fd_chk_lin_va:
    lea r8, [rdi + rsi]
    cmp r8, rdi
    jb .bad
    mov rax, FD_VA_HEAP
    cmp rdi, rax
    jb .bad
    add rax, FD_HEAP_BYTES
    cmp r8, rax
    jbe .ok
    mov rax, FD_VA_UPPER
    cmp rdi, rax
    jb .bad
    add rax, 0x0C000000                      ; 192 MiB upper linear pool
    cmp r8, rax
    jbe .ok
    cmp dword [fd_bridge_fd], 0
    jl .bad
    mov rax, FD_VA_GTT
    cmp rdi, rax
    jb .bad
    add rax, FD_GTT_BYTES                    ; 512 MiB Ring-0 PCIe Host GTT!
    cmp r8, rax
    jbe .ok
.bad:
    mov eax, -1
    ret
.ok:
    xor eax, eax
    ret

; fd_parse_dma_req() -> eax (0=ok, -1=bad)
; a3==0: heap offsets (a0=src_off, a1=dst_off, a2=bytes)
; a3==1: full 64-bit GPU VAs (a0/a4=src_va, a1/a5=dst_va, a2=bytes)
fd_parse_dma_req:
    mov edx, dword [ipc_req + FREQ_A2]       ; bytes
    test edx, edx
    jz .bad
    cmp dword [ipc_req + FREQ_A3], 0
    jne .va_mode
    mov eax, dword [ipc_req + FREQ_A0]       ; src_off
    mov ecx, dword [ipc_req + FREQ_A1]       ; dst_off
    add rax, FD_VA_HEAP
    add rcx, FD_VA_HEAP
    jmp .chk_both
.va_mode:
    mov eax, dword [ipc_req + FREQ_A4]
    shl rax, 32
    mov r8d, dword [ipc_req + FREQ_A0]
    or rax, r8
    mov ecx, dword [ipc_req + FREQ_A5]
    shl rcx, 32
    mov r8d, dword [ipc_req + FREQ_A1]
    or rcx, r8
.chk_both:
    push rax
    push rcx
    push rdx
    mov rdi, rax
    mov rsi, rdx
    call fd_chk_lin_va
    test eax, eax
    jnz .bad_pop
    mov rdi, qword [rsp + 8]
    mov rsi, qword [rsp + 0]
    call fd_chk_lin_va
    test eax, eax
    jnz .bad_pop
    pop rdx
    pop rcx
    pop rax
    mov qword [dma_desc + M2MF_SRC_VA], rax
    mov qword [dma_desc + M2MF_DST_VA], rcx
    ; 64 KiB / 4 KiB / 512 B lines (supports 1080p NV12 UV = 1,036,800 = 512*2025!)
    mov eax, edx
    mov ecx, 1
    test edx, 0xFFFF
    jnz .chk4k
    cmp edx, 65536
    jb .chk4k
    mov eax, 65536
    mov ecx, edx
    shr ecx, 16
    cmp ecx, 2047
    ja .bad
    jmp .set_lines
.chk4k:
    test edx, 0xFFF
    jnz .chk512
    cmp edx, 4096
    jb .chk512
    mov eax, 4096
    mov ecx, edx
    shr ecx, 12
    cmp ecx, 65535
    ja .bad
    jmp .set_lines
.chk512:
    test edx, 0x1FF
    jnz .chk1l
    cmp edx, 512
    jb .chk1l
    mov eax, 512
    mov ecx, edx
    shr ecx, 9
    cmp ecx, 65535
    ja .bad
    jmp .set_lines
.chk1l:
    cmp eax, 65536
    ja .bad
.set_lines:
    mov dword [dma_desc + M2MF_BYTES], eax
    mov dword [dma_desc + M2MF_LINES], ecx
    xor eax, eax
    ret
.bad_pop:
    add rsp, 24
.bad:
    mov eax, -1
    ret

; fd_parse_launch_req(edi=client_fd) -> eax (0=ok, -1=bad, -99=eof)
fd_parse_launch_req:
    push rbx
    mov ebx, edi
    mov eax, dword [ipc_req + FREQ_A9]       ; cb0_words (<= 64)
    cmp eax, 64
    ja .bad
    mov ecx, dword [ipc_req + FREQ_A0]       ; code_off
    cmp ecx, FD_CODE_MAX
    jae .bad
    test eax, eax
    jz .fill
    shl eax, 2
    mov edi, ebx
    lea rsi, [cb0_stage]
    mov edx, eax
    call fd_read_payload
    test rax, rax
    js .eof
.fill:
    mov eax, dword [ipc_req + FREQ_A0]
    add rax, FD_VA_CODE
    mov qword [fd_cp_desc + COMP_CODE_VA], rax
    mov qword [fd_cp_desc + COMP_CB0_VA], FD_VA_CB0
    mov dword [fd_cp_desc + COMP_CB0_SIZE], 256
    mov eax, dword [ipc_req + FREQ_A9]
    mov dword [fd_cp_desc + COMP_CB0_WORDS], eax
    lea rax, [cb0_stage]
    mov qword [fd_cp_desc + COMP_CB0_SRC], rax
    mov eax, dword [ipc_req + FREQ_A1]
    mov dword [fd_cp_desc + COMP_GRID_X], eax
    mov eax, dword [ipc_req + FREQ_A2]
    mov dword [fd_cp_desc + COMP_GRID_Y], eax
    mov eax, dword [ipc_req + FREQ_A3]
    mov dword [fd_cp_desc + COMP_GRID_Z], eax
    mov eax, dword [ipc_req + FREQ_A4]
    mov dword [fd_cp_desc + COMP_BLOCK_X], eax
    mov eax, dword [ipc_req + FREQ_A5]
    mov dword [fd_cp_desc + COMP_BLOCK_Y], eax
    mov eax, dword [ipc_req + FREQ_A6]
    mov dword [fd_cp_desc + COMP_BLOCK_Z], eax
    mov eax, dword [ipc_req + FREQ_A7]
    mov dword [fd_cp_desc + COMP_GPR_ALLOC], eax
    mov eax, dword [ipc_req + FREQ_A8]
    mov dword [fd_cp_desc + COMP_SHARED_SZ], eax
    xor eax, eax
    pop rbx
    ret
.bad:
    mov eax, -1
    pop rbx
    ret
.eof:
    mov eax, -99
    pop rbx
    ret

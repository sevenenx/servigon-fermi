; libfermi_ipc_p2.inc - fermi_rpc_noreply, fermi_rpc, fermi_open, fermi_close

; int fermi_rpc_noreply(ctx, op, args, payload, plen)
pfunc fermi_rpc_noreply
    cmp dword [rdi + OFF_FC_R0], 0
    je .nr_chk_shm
    xor r9d, r9d
    call PLT.fermi_r0_rpc
    pret
.nr_chk_shm:
    cmp qword [rdi + OFF_FC_SHM], 0
    je .nr_sock
    cmp r8, FSHM_MAX_DATA
    ja .nr_sock
    cmp esi, FIPC_OP_PUSH_RAW_ASYNC
    je .nr_shm
    cmp esi, FIPC_OP_LAUNCH_ASYNC
    je .nr_shm
    cmp esi, FIPC_OP_DMA_ASYNC
    jne .nr_sock
.nr_shm: xor r9d, r9d
    call PLT.fermi_shm_rpc
    pret
.nr_sock: push rbx
    push r12
    push r13
    push r14
    sub rsp, 112
    mov rbx, rdi
    mov r12, rcx
    mov r13, r8
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [rsp], FIPC_MAGIC
    or esi, FIPC_FLAG_NOREPLY
    mov [rsp + 4], esi
    test rdx, rdx
    jz .chk_fit
    lea rdi, [rsp + 8]
    mov rsi, rdx
    mov ecx, 10
    rep movsd
.chk_fit: lea r14, [r13 + 64]
    cmp r14, FERMI_TXBUF_CAP
    jbe .buf_path
    mov rdi, rbx
    call fermi_flush_tx
    test eax, eax
    jnz .ret
    mov [rsp + 64], rsp
    mov qword [rsp + 72], 64
    mov [rsp + 80], r12
    mov [rsp + 88], r13
    mov edx, 1
    mov ecx, 2
    test r13, r13
    cmovnz edx, ecx
    mov edi, [rbx + OFF_FC_FD]
    lea rsi, [rsp + 64]
    call writev_all
    jmp .ret
.buf_path: mov rax, [rbx + OFF_FC_TXLEN]
    add rax, r14
    cmp rax, FERMI_TXBUF_CAP
    jbe .append
    mov rdi, rbx
    call fermi_flush_tx
    test eax, eax
    jnz .ret
.append: mov rax, [rbx + OFF_FC_TXLEN]
    lea rdi, [rbx + OFF_FC_TXBUF + rax]
    mov rsi, rsp
    mov ecx, 8
    rep movsq
    add rax, 64
    test r12, r12
    jz .set_len
    test r13, r13
    jz .set_len
    mov [rsp + 96], rax
    lea rdi, [rbx + OFF_FC_TXBUF + rax]
    mov rsi, r12
    mov rdx, r13
    call PLT.memcpy
    mov rax, [rsp + 96]
    add rax, r13
.set_len: mov [rbx + OFF_FC_TXLEN], rax
    mov dword [rbx + OFF_FC_ASYNC], 1
    xor eax, eax
.ret: add rsp, 112
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_rpc_noreply

; int fermi_rpc(ctx, op, args, payload, plen, rep)
pfunc fermi_rpc
    cmp dword [rdi + OFF_FC_R0], 0
    je .chk_shm
    call PLT.fermi_r0_rpc
    pret
.chk_shm:
    cmp qword [rdi + OFF_FC_SHM], 0
    je .sock
    cmp r8, FSHM_MAX_DATA
    ja .sock
    cmp esi, FIPC_OP_RD_VRAM
    je .sock
    cmp esi, FIPC_OP_GTT_ALLOC
    je .sock
    cmp esi, FIPC_OP_SHM_RING
    je .sock
    cmp esi, FIPC_OP_SHUTDN
    je .sock
    call PLT.fermi_shm_rpc
    pret
.sock: push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 152
    mov rbx, rdi
    mov r12d, esi
    mov r13, rcx
    mov r14, r8
    mov r15, r9
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [rsp], FIPC_MAGIC
    mov [rsp + 4], r12d
    test rdx, rdx
    jz .iov_build
    lea rdi, [rsp + 8]
    mov rsi, rdx
    mov ecx, 10
    rep movsd
.iov_build: xor edx, edx
    mov rax, [rbx + OFF_FC_TXLEN]
    test rax, rax
    jz .add_req
    lea rcx, [rbx + OFF_FC_TXBUF]
    mov [rsp + 64], rcx
    mov [rsp + 72], rax
    mov qword [rbx + OFF_FC_TXLEN], 0
    inc edx
.add_req: mov eax, edx
    shl rax, 4
    mov [rsp + 64 + rax], rsp
    mov qword [rsp + 72 + rax], 64
    inc edx
    test r13, r13
    jz .do_wv
    test r14, r14
    jz .do_wv
    mov eax, edx
    shl rax, 4
    mov [rsp + 64 + rax], r13
    mov [rsp + 72 + rax], r14
    inc edx
.do_wv: mov edi, [rbx + OFF_FC_FD]
    lea rsi, [rsp + 64]
    call writev_all
    test eax, eax
    jnz .ret
    lea rsi, [rsp + 112]
    test r15, r15
    cmovnz rsi, r15
    mov r15, rsi
    mov edi, [rbx + OFF_FC_FD]
    mov edx, 32
    call fermi_sock_read
    test eax, eax
    jnz .ret
    cmp r12d, FIPC_OP_SYNC
    je .clr_a
    cmp r12d, FIPC_OP_PUSH_RAW
    je .clr_a
    cmp r12d, FIPC_OP_LAUNCH
    je .clr_a
    cmp r12d, FIPC_OP_DMA_CPY
    jne .ret_st
.clr_a: mov dword [rbx + OFF_FC_ASYNC], 0
.ret_st: mov eax, [r15 + REP_STATUS]
.ret: add rsp, 152
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_rpc

include 'libfermi_ipc_p2_s2.inc'

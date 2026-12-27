; =============================================================================
; libfermi_ring0_p2.inc - Direct Ring-0 RPC Dispatcher (Zero fermi-daemon!)
; =============================================================================

; int fermi_r0_rpc(ctx, op, args, payload, plen, rep)
pfunc fermi_r0_rpc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 120                ; [rsp]=scratch(96B)
    mov rbx, rdi                ; ctx
    mov r12d, esi               ; op
    mov r13, rdx                ; args
    mov r14, rcx                ; payload
    mov r15, r9                 ; rep
    test r15, r15
    jz .disp
    mov qword [r15 + 0], 0
    mov qword [r15 + 8], 0
    mov qword [r15 + 16], 0
    mov qword [r15 + 24], 0
.disp:
    cmp r12d, FIPC_OP_ALLOC
    je .op_alloc
    cmp r12d, FIPC_OP_FREE
    je .op_free
    cmp r12d, FIPC_OP_PUSH_RAW
    je .op_push
    cmp r12d, FIPC_OP_PUSH_RAW_ASYNC
    je .op_push_async
    cmp r12d, FIPC_OP_CODE_ALLOC
    je .op_code
    cmp r12d, FIPC_OP_LAUNCH
    je .op_launch
    cmp r12d, FIPC_OP_LAUNCH_ASYNC
    je .op_launch
    cmp r12d, FIPC_OP_DMA_CPY
    je .op_dma
    cmp r12d, FIPC_OP_DMA_ASYNC
    je .op_dma
    cmp r12d, FIPC_OP_SYNC
    je .op_sync
    cmp r12d, FIPC_OP_BOOST
    je .op_boost
    cmp r12d, FIPC_OP_RESET_CHAN
    je .ret_ok
    cmp r12d, FIPC_OP_WATCHDOG_TEST
    je .ret_ok
    cmp r12d, FIPC_OP_INFO
    je .op_stat
    cmp r12d, FIPC_OP_STATS
    je .op_stat
    cmp r12d, FIPC_OP_MEM_INFO
    je .op_stat
    cmp r12d, FIPC_OP_BRIDGE_INFO
    je .op_stat
    cmp r12d, FIPC_OP_DAEMON_ID
    je .op_stat
    mov eax, -ENODEV
    jmp .ret
.op_code: call r0_op_code_alloc
    jmp .ret
.op_launch: call r0_op_launch
    jmp .ret
.op_dma: call r0_op_dma_copy
    jmp .ret
.op_alloc: mov eax, [r13 + 0]
    mov [rsp + 0], rax
    mov eax, [r13 + 4]
    mov [rsp + 8], rax
    mov eax, [r13 + 8]
    mov [rsp + 16], eax
    mov dword [rsp + 20], 0
    mov qword [rsp + 24], 0
    mov rdi, rbx
    mov esi, R0_IOC_VRAM_ALLOC
    mov edx, R0_DRM_VRAM_ALLOC
    mov rcx, rsp
    call r0_ioctl_cmd
    test eax, eax
    jnz .ret
    test r15, r15
    jz .ret
    mov rcx, [rsp + 24]
    mov [r15 + REP_Q0], rcx
    jmp .ret
.op_free: mov eax, [r13 + 0]
    mov edx, [r13 + 4]
    shl rdx, 32
    or rax, rdx
    mov [rsp + 0], rax
    mov qword [rsp + 8], 0
    mov rdi, rbx
    mov esi, R0_IOC_VRAM_FREE
    mov edx, R0_DRM_VRAM_FREE
    mov rcx, rsp
    call r0_ioctl_cmd
    jmp .ret
.op_push_async: mov ecx, 1
    jmp .push_go
.op_push: xor ecx, ecx
.push_go: mov rsi, r14
    mov edx, [r13 + 0]
    mov r8, r15
    call r0_submit_pb
    jmp .ret
.op_sync:
    mov rax, [rbx + OFF_FC_R0FNC]
    mov [rsp + 0], rax
    mov dword [rsp + 8], 2000
    mov dword [rsp + 12], 0
    mov qword [rsp + 16], 0
    mov rdi, rbx
    mov esi, R0_IOC_FENCE_WAIT
    mov edx, R0_DRM_FENCE_WAIT
    mov rcx, rsp
    call r0_ioctl_cmd
    mov dword [rbx + OFF_FC_ASYNC], 0
    jmp .ret
.op_boost:
    mov eax, [r13 + 0]
    mov ecx, 2
    test eax, eax
    mov edx, 1
    cmovnz ecx, edx             ; 1=turbo, 2=balanced
    mov [rsp + 0], ecx
    mov dword [rsp + 4], 0
    mov rdi, rbx
    mov esi, R0_IOC_PM_CTL
    mov edx, R0_DRM_PM_CTL
    mov rcx, rsp
    call r0_ioctl_cmd
    jmp .ret
.op_stat:
    mov rdi, rbx
    mov esi, R0_IOC_GPU_STAT
    mov edx, R0_DRM_GPU_STAT
    mov rcx, rsp
    call r0_ioctl_cmd
    test eax, eax
    jnz .ret
    test r15, r15
    jz .ret
    mov ecx, [rsp + 8]
    mov [r15 + REP_THERM], ecx
    mov ecx, [rsp + 4]
    mov [r15 + REP_MHZ], ecx
    cmp r12d, FIPC_OP_STATS
    je .st_stats
    cmp r12d, FIPC_OP_MEM_INFO
    je .st_mem
    cmp r12d, FIPC_OP_BRIDGE_INFO
    je .st_br
    cmp r12d, FIPC_OP_DAEMON_ID
    je .st_did
.st_vram: mov rcx, [rsp + 32]
    mov [r15 + REP_Q0], rcx
    mov rcx, [rsp + 40]
    mov [r15 + REP_Q1], rcx
    jmp .ret_ok
.st_stats: mov ecx, [rsp + 72]
    mov [r15 + REP_AUX], ecx
    mov rcx, [rsp + 64]
    mov [r15 + REP_Q0], rcx
    mov rcx, [rsp + 80]
    mov [r15 + REP_Q1], rcx
    jmp .ret_ok
.st_mem: mov eax, [rsp + 16]
    shl eax, 16
    or eax, 0x0100
    cmp dword [rsp + 12], 1
    jne .m1
    or eax, 1
.m1: mov [r15 + REP_AUX], eax
    jmp .st_vram
.st_br: mov dword [r15 + REP_AUX], 3
    mov rcx, [rsp + 48]
    mov [r15 + REP_Q0], rcx
    mov rcx, [rsp + 88]
    mov [r15 + REP_Q1], rcx
    jmp .ret_ok
.st_did: mov eax, [rsp + 0]
    shl rax, 32
    mov [r15 + REP_Q0], rax
    mov eax, [rsp + 20]
    mov [r15 + REP_Q1], rax
.ret_ok: xor eax, eax
.ret: add rsp, 120
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_r0_rpc
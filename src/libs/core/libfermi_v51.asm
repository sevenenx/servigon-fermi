; =============================================================================
; libfermi_v51.asm - v5.1 Daemon Identity, Watchdog Self-Heal & Reset C ABI
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn fermi_rpc
extrn fermi_adv_detile_rt
extrn fermi_sync

section '.text' executable align 16

; int fermi_daemon_info(fermi_ctx_t *ctx, fermi_daemon_id_t *out)
pfunc fermi_daemon_info
    push rbx
    sub rsp, 40                 ; [rsp]=rep(32B)
    test rdi, rdi
    jz .einval
    mov rbx, rsi
    mov esi, FIPC_OP_DAEMON_ID
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call PLT.fermi_rpc
    test eax, eax
    jnz .ret
    test rbx, rbx
    jz .ret
    mov rcx, [rsp + REP_Q0]
    mov [rbx + DID_PID], ecx
    shr rcx, 32
    mov [rbx + DID_ABI], ecx
    mov rcx, [rsp + REP_Q1]
    mov [rbx + DID_RESETS], rcx
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 40
    pop rbx
    pret
pendfunc fermi_daemon_info

; int fermi_reset_chan(fermi_ctx_t *ctx, uint64_t *resets_out)
pfunc fermi_reset_chan
    push rbx
    sub rsp, 40
    test rdi, rdi
    jz .einval
    mov rbx, rsi
    mov esi, FIPC_OP_RESET_CHAN
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call PLT.fermi_rpc
    test eax, eax
    jnz .ret
    test rbx, rbx
    jz .ret
    mov rcx, [rsp + REP_Q0]
    mov [rbx], rcx
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 40
    pop rbx
    pret
pendfunc fermi_reset_chan

; int fermi_watchdog_test(fermi_ctx_t *ctx, uint64_t *resets_out)
pfunc fermi_watchdog_test
    push rbx
    sub rsp, 40
    test rdi, rdi
    jz .einval
    mov rbx, rsi
    mov esi, FIPC_OP_WATCHDOG_TEST
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call PLT.fermi_rpc
    test eax, eax
    jnz .ret
    test rbx, rbx
    jz .ret
    mov rcx, [rsp + REP_Q0]
    mov [rbx], rcx
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 40
    pop rbx
    pret
pendfunc fermi_watchdog_test

; int fermi_prime_present_dmabuf(ctx, pm, bl_va, tm, int *fd_out, uint32_t *stride_out)
; Zero-copy 0x9039 M2MF detile -> Ring-0 PCIe GTT dma-buf FD (0 CPU pixel copy!)
pfunc fermi_prime_present_dmabuf
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=fd_out, [8]=stride_out, [16]=tm
    test rdi, rdi
    jz .einval
    test rsi, rsi
    jz .einval
    cmp dword [rsi + OFF_PM_TGTT], 0
    je .nodev
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; pm
    mov [rsp], r8               ; fd_out
    mov [rsp + 8], r9           ; stride_out
    mov [rsp + 16], ecx         ; tm
    mov r13d, [r12 + OFF_PM_CUR]
    and r13d, 1
    imul r14, r13, SZ_FERMI_GTT
    lea r14, [r12 + OFF_PM_GTT + r14] ; gtt[cur]
    sub rsp, 16
    mov eax, [rsp + 16 + 16]
    mov [rsp], rax              ; 7th arg = tile_mode
    mov rdi, rbx
    mov rsi, rdx                ; bl_va
    mov rdx, [r14 + GTT_VA]     ; dst_linear_va (PCIe GTT dma-buf!)
    mov ecx, [r12 + OFF_PM_RTW]
    mov r8d, [r12 + OFF_PM_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    add rsp, 16
    test eax, eax
    jnz .ret
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    jnz .ret
    mov rdx, [rsp]
    test rdx, rdx
    jz .st
    mov eax, [r14 + GTT_FD]
    mov [rdx], eax
.st:
    mov rdx, [rsp + 8]
    test rdx, rdx
    jz .flip
    mov eax, [r12 + OFF_PM_RTW]
    shl eax, 2
    mov [rdx], eax
.flip:
    xor r13d, 1
    mov [r12 + OFF_PM_CUR], r13d
    xor eax, eax
    jmp .ret
.nodev:
    mov eax, -ENODEV
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_prime_present_dmabuf

pic_noexec_stack

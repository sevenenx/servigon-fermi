; =============================================================================
; libfermi_shm.asm - v5.1 Client Lockless 256 KiB memfd SHM Command Ring
; Zero AF_UNIX write/read syscalls per draw/launch/DMA/sync when active!
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

SOL_SOCKET       = 1
SCM_RIGHTS       = 1
MSG_CMSG_CLOEXEC = 0x40000000
SYS_FUTEX        = 202
FUTEX_WAIT       = 0

extrn __errno_location
extrn recvmsg
extrn mmap
extrn munmap
extrn close
extrn write
extrn memcpy
extrn fermi_flush_tx
extrn fermi_sock_write

section '.text' executable align 16

; void fermi_shm_attach(fermi_ctx_t *ctx) - negotiates FIPC_OP_SHM_RING (27)
pfunc fermi_shm_attach
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 216                ; [0]=req(64), [64]=rep(32), [96]=iov(16), [112]=msghdr(56), [168]=cbuf(32)
    mov rbx, rdi
    mov qword [rbx + OFF_FC_SHM], 0
    mov dword [rbx + OFF_FC_REFD], -1
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [rsp], FIPC_MAGIC
    mov dword [rsp + 4], FIPC_OP_SHM_RING
    mov edi, [rbx + OFF_FC_FD]
    mov rsi, rsp
    mov edx, 64
    call PLT.fermi_sock_write
    test eax, eax
    jnz .ret
    xor r14d, r14d              ; got_bytes = 0
    mov r12d, -1                ; mfd
    mov r13d, -1                ; efd
.rcv:
    cmp r14, 32
    jae .rcv_done
    lea rax, [rsp + 64 + r14]
    mov [rsp + 96], rax
    mov eax, 32
    sub rax, r14
    mov [rsp + 104], rax
    lea rdi, [rsp + 112]
    xor eax, eax
    mov ecx, 11
    rep stosq
    lea rax, [rsp + 96]
    mov [rsp + 112 + 0x10], rax
    mov qword [rsp + 112 + 0x18], 1
    lea rax, [rsp + 168]
    mov [rsp + 112 + 0x20], rax
    mov qword [rsp + 112 + 0x28], 32
    mov edi, [rbx + OFF_FC_FD]
    lea rsi, [rsp + 112]
    mov edx, MSG_CMSG_CLOEXEC
    call PLT.recvmsg
    test rax, rax
    jg .parse
    jz .cl_out
    call PLT.__errno_location
    cmp dword [rax], EINTR
    je .rcv
    jmp .cl_out
.parse:
    add r14, rax
    mov rcx, [rsp + 112 + 0x28]
    cmp rcx, 24
    jb .rcv
    cmp dword [rsp + 168 + 8], SOL_SOCKET
    jne .rcv
    cmp dword [rsp + 168 + 12], SCM_RIGHTS
    jne .rcv
    cmp qword [rsp + 168], 24
    jb .rcv
    mov r12d, [rsp + 168 + 16]  ; mfd
    mov r13d, [rsp + 168 + 20]  ; efd
    jmp .rcv
.rcv_done:
    cmp dword [rsp + 64 + REP_STATUS], 0
    jne .cl_out
    test r12d, r12d
    js .cl_out
    test r13d, r13d
    js .cl_out
    xor edi, edi
    mov esi, FSHM_SIZE
    mov edx, 3                  ; PROT_READ | PROT_WRITE
    mov ecx, 1                  ; MAP_SHARED
    mov r8d, r12d
    xor r9d, r9d
    call PLT.mmap
    mov r15, rax
    mov edi, r12d
    call PLT.close
    mov r12d, -1
    cmp r15, -1
    je .cl_out
    cmp dword [r15], FSHM_MAGIC
    jne .unmap_out
    mov [rbx + OFF_FC_SHM], r15
    mov [rbx + OFF_FC_REFD], r13d
    jmp .ret
.unmap_out:
    mov rdi, r15
    mov esi, FSHM_SIZE
    call PLT.munmap
.cl_out:
    test r12d, r12d
    js .cl_e
    mov edi, r12d
    call PLT.close
.cl_e:
    test r13d, r13d
    js .ret
    mov edi, r13d
    call PLT.close
.ret:
    add rsp, 216
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_shm_attach

; void fermi_shm_detach(fermi_ctx_t *ctx)
pfunc fermi_shm_detach
    push rbx
    sub rsp, 8
    mov rbx, rdi
    mov rdi, [rbx + OFF_FC_SHM]
    test rdi, rdi
    jz .cl_efd
    mov qword [rbx + OFF_FC_SHM], 0
    mov esi, FSHM_SIZE
    call PLT.munmap
.cl_efd:
    mov edi, [rbx + OFF_FC_REFD]
    test edi, edi
    js .done
    mov dword [rbx + OFF_FC_REFD], -1
    call PLT.close
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc fermi_shm_detach

include 'libfermi_shm_rpc.inc'
pic_noexec_stack

; =============================================================================
; libfermi_gtt.asm - 100% Pure FASM2 Ring-0 PCIe GTT Allocator & SCM_RIGHTS FD
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

SOL_SOCKET       = 1
SCM_RIGHTS       = 1
MSG_CMSG_CLOEXEC = 0x40000000

extrn __errno_location
extrn recvmsg
extrn mmap
extrn munmap
extrn close
extrn fermi_rpc
extrn fermi_flush_tx
extrn fermi_sock_write

section '.text' executable align 16

pfunc fermi_bridge_stat
    push rbx
    sub rsp, 40                 ; [rsp]=rep(32B)
    test rdi, rdi
    jz .ei
    test rsi, rsi
    jz .ei
    mov rbx, rsi
    mov qword [rbx], 0
    mov qword [rbx + 8], 0
    mov qword [rbx + 16], 0
    mov qword [rbx + 24], 0
    mov qword [rbx + 32], 0
    mov esi, FIPC_OP_BRIDGE_INFO
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call PLT.fermi_rpc
    test eax, eax
    jnz .r
    mov ecx, [rsp + REP_AUX]
    mov eax, ecx
    and eax, 1
    mov [rbx + BR_ACTIVE], eax
    mov edx, ecx
    shr edx, 1
    and edx, 1
    mov [rbx + BR_MSI], edx
    shr ecx, 8
    mov [rbx + BR_WAKE_US], ecx
    mov rcx, [rsp + REP_Q0]
    mov [rbx + BR_GTT_USED], rcx
    xor ecx, ecx
    mov edx, FERMI_GTT_BYTES
    test eax, eax
    cmovnz rcx, rdx
    mov [rbx + BR_GTT_TOT], rcx
    mov rcx, [rsp + REP_Q1]
    mov [rbx + BR_IRQ_CNT], rcx
    xor eax, eax
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 40
    pop rbx
    pret
pendfunc fermi_bridge_stat

; int fermi_gtt_alloc(ctx, bytes, out)
; Locals (5 callee=40B, sub rsp, 216 -> aligned):
;  [rsp+0]=req(64B), [rsp+64]=rep(32B), [rsp+96]=iov(16B),
;  [rsp+112]=msghdr(56B), [rsp+168]=cbuf(24B), [rsp+192]=fa[10](40B? wait: reuse req!)
pfunc fermi_gtt_alloc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 232
    test rdi, rdi
    jz .ei
    cmp dword [rdi + OFF_FC_R0], 0
    jne .enodev_r0
    test rdx, rdx
    jz .ei
    test rsi, rsi
    jz .ei
    cmp rsi, (128 shl 20)
    ja .ei
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; bytes
    mov r13, rdx                ; out
    mov qword [r13], 0
    mov qword [r13 + 8], 0
    mov qword [r13 + 16], 0
    mov qword [r13 + 24], 0
    mov dword [r13 + GTT_FD], -1
    call PLT.fermi_flush_tx
    test eax, eax
    jnz .ret
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov dword [rsp], FIPC_MAGIC
    mov dword [rsp + 4], FIPC_OP_GTT_ALLOC
    mov [rsp + 8], r12d
    mov edi, [rbx + OFF_FC_FD]
    mov rsi, rsp
    mov edx, 64
    call PLT.fermi_sock_write
    test eax, eax
    jnz .ret
    mov qword [rsp + 64], 0
    mov qword [rsp + 72], 0
    mov qword [rsp + 80], 0
    mov qword [rsp + 88], 0
    xor r14d, r14d              ; got = 0
    mov r15d, -1                ; got_fd = -1
.rcv:
    cmp r14, 32
    jae .rcv_done
    lea rax, [rsp + 64 + r14]
    mov [rsp + 96], rax         ; iov.iov_base
    mov eax, 32
    sub rax, r14
    mov [rsp + 104], rax        ; iov.iov_len
    lea rdi, [rsp + 112]
    xor eax, eax
    mov ecx, 10                 ; zero msghdr(56) + cbuf(24) = 80B
    rep stosq
    lea rax, [rsp + 96]
    mov [rsp + 112 + 0x10], rax ; msg_iov
    mov qword [rsp + 112 + 0x18], 1 ; msg_iovlen
    lea rax, [rsp + 168]
    mov [rsp + 112 + 0x20], rax ; msg_control
    mov qword [rsp + 112 + 0x28], 24 ; msg_controllen
    mov edi, [rbx + OFF_FC_FD]
    lea rsi, [rsp + 112]
    mov edx, MSG_CMSG_CLOEXEC
    call PLT.recvmsg
    test rax, rax
    jg .parse_cmsg
    jz .ereset
    call PLT.__errno_location
    mov eax, [rax]
    cmp eax, EINTR
    je .rcv
    neg eax
    jmp .cl_fd_ret
.parse_cmsg:
    add r14, rax
    ; Scan cmsg headers in [rsp+168 .. +msg_controllen)
    mov rcx, [rsp + 112 + 0x28] ; controllen
    lea rdx, [rsp + 168]        ; c
    lea r8, [rdx + rcx]         ; end
.cloop:
    lea rax, [rdx + 16]
    cmp rax, r8
    ja .rcv
    mov r9, [rdx]               ; cmsg_len
    cmp r9, 16
    jb .rcv
    lea rax, [rdx + r9]
    cmp rax, r8
    ja .rcv
    cmp dword [rdx + 8], SOL_SOCKET
    jne .cnext
    cmp dword [rdx + 12], SCM_RIGHTS
    jne .cnext
    cmp r9, 20
    jb .cnext
    mov eax, [rdx + 16]         ; fd_tmp
    test r15d, r15d
    js .take_fd
    mov [rsp + 192], rdx
    mov [rsp + 200], r8
    mov [rsp + 208], r9
    mov edi, eax
    call PLT.close
    mov r9, [rsp + 208]
    mov r8, [rsp + 200]
    mov rdx, [rsp + 192]
    jmp .cnext

include 'libfermi_gtt_s2.inc'

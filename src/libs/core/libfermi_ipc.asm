; =============================================================================
; libfermi_ipc.asm - 100% Pure FASM2 Coalesced writev() + NOREPLY AF_UNIX IPC
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn __errno_location
extrn write
extrn read
extrn writev
extrn socket
extrn connect
extrn close
extrn calloc
extrn malloc
extrn free
extrn memcpy
extrn strncpy
extrn fopen
extrn fseek
extrn ftell
extrn fread
extrn fclose
extrn fermi_free
extrn fermi_gtt_free
extrn fermi_shm_attach
extrn fermi_shm_detach
extrn fermi_shm_rpc
extrn fermi_r0_try_open
extrn fermi_r0_rpc
extrn getenv
extrn snprintf

section '.rodata' align 8
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_env_xdg
    db 'XDG_RUNTIME_DIR', 0
pendobj k_env_xdg
plobj k_fmt_xdg
    db '%s/fermi_drv.sock', 0
pendobj k_fmt_xdg
plobj k_rb
    db 'rb', 0
pendobj k_rb

section '.text' executable align 16

; int fermi_sock_write(int fd, const void *buf, size_t n)
pfunc fermi_sock_write
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12, rsi
    mov r13, rdx
.l: test r13, r13
    jz .ok
    mov edi, ebx
    mov rsi, r12
    mov rdx, r13
    call PLT.write
    test rax, rax
    jg .adv
    jz .epipe
    call PLT.__errno_location
    mov eax, [rax]
    cmp eax, EINTR
    je .l
    neg eax
    jmp .ret
.adv: add r12, rax
    sub r13, rax
    jmp .l
.epipe: mov eax, -EPIPE
    jmp .ret
.ok: xor eax, eax
.ret: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_sock_write
; int fermi_sock_read(int fd, void *buf, size_t n)
pfunc fermi_sock_read
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12, rsi
    mov r13, rdx
.l: test r13, r13
    jz .ok
    mov edi, ebx
    mov rsi, r12
    mov rdx, r13
    call PLT.read
    test rax, rax
    jg .adv
    jz .ereset
    call PLT.__errno_location
    mov eax, [rax]
    cmp eax, EINTR
    je .l
    neg eax
    jmp .ret
.adv: add r12, rax
    sub r13, rax
    jmp .l
.ereset: mov eax, -ECONNRESET
    jmp .ret
.ok: xor eax, eax
.ret: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_sock_read

; int fermi_flush_tx(fermi_ctx_t *ctx)
pfunc fermi_flush_tx
    test rdi, rdi
    jz .ok
    mov rdx, [rdi + OFF_FC_TXLEN]
    test rdx, rdx
    jz .ok
    mov qword [rdi + OFF_FC_TXLEN], 0
    lea rsi, [rdi + OFF_FC_TXBUF]
    mov edi, [rdi + OFF_FC_FD]
    call fermi_sock_write
    pret
.ok: xor eax, eax
    pret
pendfunc fermi_flush_tx
; static int writev_all(int fd, struct iovec *iov, int iovcnt)
plfunc writev_all
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi
    mov r12, rsi
    mov r13d, edx
    xor r14d, r14d
.l: cmp r14d, r13d
    jge .ok
    mov edi, ebx
    mov eax, r14d
    shl rax, 4
    lea rsi, [r12 + rax]
    mov edx, r13d
    sub edx, r14d
    call PLT.writev
    test rax, rax
    jg .adv
    jz .epipe
    call PLT.__errno_location
    mov eax, [rax]
    cmp eax, EINTR
    je .l
    neg eax
    jmp .ret
.adv: mov rcx, rax
.sk: cmp r14d, r13d
    jge .l
    mov eax, r14d
    shl rax, 4
    mov rdx, [r12 + rax + 8]
    cmp rcx, rdx
    jb .part
    sub rcx, rdx
    inc r14d
    jmp .sk
.part: test rcx, rcx
    jz .l
    add [r12 + rax], rcx
    sub [r12 + rax + 8], rcx
    jmp .l
.epipe: mov eax, -EPIPE
    jmp .ret
.ok: xor eax, eax
.ret: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc writev_all

include 'libfermi_ipc_p2.inc'
include 'libfermi_ipc_p3.inc'
pic_noexec_stack

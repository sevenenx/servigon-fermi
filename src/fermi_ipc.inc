; =============================================================================
; fermi_ipc.inc - Zero-Libc Ring-3 Microkernel-Style GPU IPC Wire Protocol
; Shared by fermi-daemon (server) and fermi-client (client); portable to Servigon.
; =============================================================================

SYS_POLL             = 7
SYS_RT_SIGPROCMASK   = 14
SYS_GETPID           = 39
SYS_SOCKET           = 41
SYS_CONNECT          = 42
SYS_ACCEPT           = 43
SYS_BIND             = 49
SYS_LISTEN           = 50
SYS_FTRUNCATE        = 77
SYS_UNLINK           = 87
SYS_FUTEX            = 202
SYS_SIGNALFD4        = 289
SYS_EVENTFD2         = 290
SYS_MEMFD_CREATE     = 319

SIG_BLOCK            = 0
SFD_NONBLOCK         = 0x00000800
SFD_CLOEXEC          = 0x00080000
EFD_NONBLOCK         = 0x00000800
EFD_CLOEXEC          = 0x00080000
MFD_CLOEXEC          = 1
FUTEX_WAIT           = 0
FUTEX_WAKE           = 1
AF_UNIX              = 1
SOCK_STREAM          = 1
POLLIN               = 1

FIPC_MAGIC           = 0x46524D31            ; 'FRM1'
FIPC_ABI_V51         = 0x0510
FSHM_MAGIC           = 0x46525348            ; 'FRSH'
FSHM_SIZE            = 0x00040000            ; 256 KiB per-client lockless SHM ring
FSHM_CLI_SEQ         = 4
FSHM_SRV_SEQ         = 8
FSHM_PLEN            = 12
FSHM_SRV_SLEEP       = 16
FSHM_CLI_WAIT        = 20
FSHM_REQ_OFF         = 64
FSHM_REP_OFF         = 128
FSHM_DATA_OFF        = 256
FSHM_MAX_DATA        = 261888
FIPC_OP_INFO         = 1
FIPC_OP_WR_VRAM      = 2
FIPC_OP_RD_VRAM      = 3
FIPC_OP_UP_CODE      = 4
FIPC_OP_DMA_CPY      = 5
FIPC_OP_LAUNCH       = 6
FIPC_OP_BOOST        = 7
FIPC_OP_LAUNCH_ASYNC = 8
FIPC_OP_DMA_ASYNC    = 9
FIPC_OP_SYNC         = 10
FIPC_OP_STATS        = 11
FIPC_OP_PUSH_RAW     = 12
FIPC_OP_ALLOC        = 13
FIPC_OP_FREE         = 14
FIPC_OP_CODE_ALLOC   = 15
FIPC_OP_MEM_INFO     = 16
FIPC_OP_DISP_RD      = 17
FIPC_OP_DISP_WR      = 18
FIPC_OP_DISP_AUX     = 19
FIPC_OP_GTT_ALLOC    = 20
FIPC_OP_GTT_FREE     = 21
FIPC_OP_BRIDGE_INFO  = 22
FIPC_OP_PUSH_RAW_ASYNC = 23
FIPC_OP_RESET_CHAN   = 24
FIPC_OP_WATCHDOG_TEST = 25
FIPC_OP_DAEMON_ID    = 26
FIPC_OP_SHM_RING     = 27
FIPC_OP_SHUTDN       = 99
FIPC_FLAG_NOREPLY    = 0x80000000

; FermiReq (64 bytes)
FREQ_MAGIC      = 0
FREQ_OP         = 4
FREQ_A0         = 8
FREQ_A1         = 12
FREQ_A2         = 16
FREQ_A3         = 20
FREQ_A4         = 24
FREQ_A5         = 28
FREQ_A6         = 32
FREQ_A7         = 36
FREQ_A8         = 40
FREQ_A9         = 44
FREQ_SIZE       = 64

; FermiRep (32 bytes)
FREP_STATUS     = 0
FREP_THERM      = 4
FREP_MHZ        = 8
FREP_AUX        = 12
FREP_Q0         = 16
FREP_Q1         = 24
FREP_SIZE       = 32

; sock_fill_un(rdi=sockaddr_110b, rsi=path_cstr) -> eax=addrlen
sock_fill_un:
    push rdi
    xor eax, eax
    mov ecx, 110
    rep stosb
    pop rdi
    mov word [rdi], AF_UNIX
    lea rdx, [rdi + 2]
    xor ecx, ecx
.cp:
    cmp ecx, 107
    jae .done
    mov al, byte [rsi + rcx]
    mov byte [rdx + rcx], al
    test al, al
    jz .done
    inc ecx
    jmp .cp
.done:
    lea eax, [ecx + 3]
    ret

; sock_read_all(edi=fd, rsi=buf, rdx=len) -> rax (0=ok, -1=eof/err)
sock_read_all:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r12, rsi
    mov r13, rdx
.lp:
    test r13, r13
    jz .ok
    mov eax, SYS_READ
    mov edi, ebx
    mov rsi, r12
    mov rdx, r13
    syscall
    cmp rax, 0
    jle .err
    add r12, rax
    sub r13, rax
    jmp .lp
.ok:
    xor eax, eax
    jmp .out
.err:
    mov rax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

; sock_write_all(edi=fd, rsi=buf, rdx=len) -> rax (0=ok, -1=err)
sock_write_all:
    push rbx
    push r12
    push r13
    mov ebx, edi
    mov r12, rsi
    mov r13, rdx
.lp:
    test r13, r13
    jz .ok
    mov eax, SYS_WRITE
    mov edi, ebx
    mov rsi, r12
    mov rdx, r13
    syscall
    cmp rax, 0
    jle .err
    add r12, rax
    sub r13, rax
    jmp .lp
.ok:
    xor eax, eax
    jmp .out
.err:
    mov rax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

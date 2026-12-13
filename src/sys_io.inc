; =============================================================================
; sys_io.inc - Zero-libc Linux x86-64 syscall & text formatting primitives
; =============================================================================

SYS_READ        = 0
SYS_WRITE       = 1
SYS_OPEN        = 2
SYS_CLOSE       = 3
SYS_MMAP        = 9
SYS_MUNMAP      = 11
SYS_EXIT        = 60

O_RDONLY        = 0
O_WRONLY        = 1
O_RDWR          = 2
O_CREAT         = 0x40
O_TRUNC         = 0x200

PROT_READ       = 1
PROT_WRITE      = 2
MAP_SHARED      = 1
MAP_PRIVATE     = 2
MAP_ANONYMOUS   = 0x20

STDOUT_FD       = 1
STDERR_FD       = 2

; io_write_fd(rdi=fd, rsi=buf, rdx=len) -> rax
io_write_fd:
    mov eax, SYS_WRITE
    syscall
    ret

; io_puts_fd(rdi=fd, rsi=cstr)
io_puts_fd:
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    xor rdx, rdx
.len_lp:
    cmp byte [r12 + rdx], 0
    je .do_wr
    inc rdx
    jmp .len_lp
.do_wr:
    mov rdi, rbx
    mov rsi, r12
    call io_write_fd
    pop r12
    pop rbx
    ret

; io_puts(rdi=cstr) -> stdout
io_puts:
    mov rsi, rdi
    mov rdi, STDOUT_FD
    jmp io_puts_fd

; io_eputs(rdi=cstr) -> stderr
io_eputs:
    mov rsi, rdi
    mov rdi, STDERR_FD
    jmp io_puts_fd

; io_put_hex_n(rdi=val, ecx=nibbles) -> stdout with "0x" prefix
io_put_hex_n:
    push rbx
    push r12
    sub rsp, 32
    mov byte [rsp], '0'
    mov byte [rsp + 1], 'x'
    mov rbx, rdi
    mov r12d, ecx
    lea r8, [rsp + 2]
    mov edx, r12d
.nib_lp:
    test edx, edx
    jz .emit
    dec edx
    mov eax, edx
    shl eax, 2
    mov rcx, rbx
    push rdx
    mov cl, al
    mov rax, rbx
    shr rax, cl
    pop rdx
    and eax, 0xF
    cmp al, 10
    jb .dig
    add al, 'a' - 10
    jmp .store
.dig:
    add al, '0'
.store:
    mov [r8], al
    inc r8
    jmp .nib_lp
.emit:
    mov rdi, STDOUT_FD
    mov rsi, rsp
    mov edx, r12d
    add edx, 2
    call io_write_fd
    add rsp, 32
    pop r12
    pop rbx
    ret

io_put_hex32:
    mov ecx, 8
    jmp io_put_hex_n

io_put_hex64:
    mov ecx, 16
    jmp io_put_hex_n

; io_put_u64(rdi=val) -> decimal to stdout
io_put_u64:
    push rbx
    sub rsp, 32
    lea rbx, [rsp + 31]
    mov rax, rdi
    test rax, rax
    jnz .div_lp
    mov byte [rbx], '0'
    dec rbx
    jmp .done
.div_lp:
    test rax, rax
    jz .done
    xor edx, edx
    mov rcx, 10
    div rcx
    add dl, '0'
    mov [rbx], dl
    dec rbx
    jmp .div_lp
.done:
    lea rsi, [rbx + 1]
    lea rdx, [rsp + 32]
    sub rdx, rsi
    mov rdi, STDOUT_FD
    call io_write_fd
    add rsp, 32
    pop rbx
    ret

.bus_ok:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    xor r8d, r8d
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 0xA0
    call i2c_wr
    xor r15d, r15d              ; ok = 0
    test eax, eax
    jz .stop
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    xor ecx, ecx
    call i2c_wr
    test eax, eax
    jz .stop
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    xor r8d, r8d
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 0xA1
    call i2c_wr
    test eax, eax
    jz .stop
    mov r15d, 1                 ; ok = 1
    mov dword [rsp + 8], 0      ; i = 0..127
.byte_loop:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
    call i2c_set
    mov byte [rsp + 12], 0      ; v = 0
    mov dword [rsp + 16], 8     ; bit cnt
.rd_bit:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov ecx, 50
.wait_scl:
    mov rax, [rbx + FDEV_BAR0]
    test dword [rax + r13], 1
    jnz .scl_hi
    push rcx
    mov edi, 10
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .wait_scl
.scl_hi:
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + r13]
    shr eax, 1
    and eax, 1
    mov cl, [rsp + 12]
    shl cl, 1
    or cl, al
    mov [rsp + 12], cl
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    dec dword [rsp + 16]
    jnz .rd_bit
    mov eax, [rsp + 8]
    mov cl, [rsp + 12]
    mov [r14 + rax], cl
    xor r8d, r8d
    cmp eax, 127
    sete r8b
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call i2c_set
    inc dword [rsp + 8]
    cmp dword [rsp + 8], 128
    jb .byte_loop
.stop:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    xor r8d, r8d
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
    call i2c_set
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call PLT.fermi_dp_pad_mode
    xor eax, eax
    mov ecx, -EIO
    test r15d, r15d
    cmovz eax, ecx
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_i2c_edid

kmod_noexec_stack

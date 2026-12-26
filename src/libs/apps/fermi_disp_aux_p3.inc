; fermi_disp_aux_p3.inc - I2C bit-bang EDID + fdp_probe_port

; static void i2c_set(gpu, reg, *st, bit, v)
plfunc aux_i2c_set
    push rbx
    push r12
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; reg
    mov eax, [rdx]
    test r8d, r8d
    jz .clr
    or eax, ecx
    jmp .st
.clr:
    not ecx
    and eax, ecx
.st:
    mov [rdx], eax
    mov edx, eax
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    mov esi, r12d
    call aux_rd
    mov edi, 10
    call PLT.usleep
    pop r12
    pop rbx
    pret
pendfunc aux_i2c_set

; static int i2c_wr(gpu, reg, *st, byte b)
plfunc aux_i2c_wr
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; reg
    mov r13, rdx                ; *st
    movzx r14d, cl              ; b
    mov r15d, 7                 ; i = 7..0
.bit_l:
    mov r8d, r14d
    mov ecx, r15d
    shr r8d, cl
    and r8d, 1
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 2
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    xor r8d, r8d
    call aux_i2c_set
    dec r15d
    jns .bit_l
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 2
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r12d
    call aux_rd
    xor r14d, r14d
    test eax, 2
    jnz .no_ack
    mov r14d, 1
.no_ack:
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    mov ecx, 1
    xor r8d, r8d
    call aux_i2c_set
    mov eax, r14d
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc aux_i2c_wr

include 'fermi_disp_aux_p3b.inc'

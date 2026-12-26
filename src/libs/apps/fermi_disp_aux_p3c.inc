; fermi_disp_aux_p3c.inc - fdp_i2c_read_edid read loop & stop

.byte_l:
    cmp dword [rsp + 8], 128
    jge .stop_cond
    mov dword [rsp + 16], 0     ; v = 0
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
    call aux_i2c_set
    mov dword [rsp + 12], 0     ; bit = 0
.rbit_l:
    cmp dword [rsp + 12], 8
    jge .rbit_done
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call aux_i2c_set
    xor r15d, r15d              ; w = 0..49
.stretch_l:
    cmp r15d, 50
    jge .sample
    mov rdi, rbx
    mov esi, r13d
    call aux_rd
    test eax, 1
    jnz .sample
    mov edi, 10
    call PLT.usleep
    inc r15d
    jmp .stretch_l
.sample:
    mov rdi, rbx
    mov esi, r13d
    call aux_rd
    shr eax, 1
    and eax, 1
    mov ecx, [rsp + 16]
    shl ecx, 1
    or ecx, eax
    mov [rsp + 16], ecx
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call aux_i2c_set
    inc dword [rsp + 12]
    jmp .rbit_l
.rbit_done:
    mov eax, [rsp + 8]
    mov cl, [rsp + 16]
    mov [r14 + rax], cl
    xor r8d, r8d
    cmp eax, 127
    jl .ack_bit
    mov r8d, 1
.ack_bit:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call aux_i2c_set
    inc dword [rsp + 8]
    jmp .byte_l
.not_ok:
    mov dword [rsp + 4], 0
.stop_cond:
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    xor r8d, r8d
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call aux_pad_mode
    mov eax, -2
    cmp dword [rsp + 4], 0
    je .ret
    xor eax, eax
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_i2c_read_edid

include 'fermi_disp_aux_p4.inc'

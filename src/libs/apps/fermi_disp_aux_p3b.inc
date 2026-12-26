; fermi_disp_aux_p3b.inc - fdp_i2c_read_edid part 1

; int fdp_i2c_read_edid(gpu, ch, i2c_reg, edid[128])
pfunc fdp_i2c_read_edid
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=st, [rsp+4]=ok, [rsp+8]=idx, [rsp+12]=bit, [rsp+16]=v
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; ch
    mov r13d, edx               ; i2c_reg
    mov r14, rcx                ; edid
    mov edx, 1
    call aux_pad_mode
    mov edi, 3000
    call PLT.usleep
    mov dword [rsp], 7          ; st = 7
    mov rdi, rbx
    mov esi, r13d
    mov edx, 7
    call PLT.fermi_disp_wr32
    mov edi, 1000
    call PLT.usleep
    mov rdi, rbx
    mov esi, r13d
    call aux_rd
    and eax, 3
    cmp eax, 3
    je .lines_ok
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call aux_pad_mode
    mov eax, -1
    jmp .ret
.lines_ok:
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
    xor r8d, r8d
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 0xA0
    call aux_i2c_wr
    test eax, eax
    jz .not_ok
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    xor ecx, ecx
    call aux_i2c_wr
    test eax, eax
    jz .not_ok
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 2
    mov r8d, 1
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
    xor r8d, r8d
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 1
    xor r8d, r8d
    call aux_i2c_set
    mov rdi, rbx
    mov esi, r13d
    mov rdx, rsp
    mov ecx, 0xA1
    call aux_i2c_wr
    test eax, eax
    jz .not_ok
    mov dword [rsp + 4], 1
    mov dword [rsp + 8], 0      ; idx = 0

include 'fermi_disp_aux_p3c.inc'

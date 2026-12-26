; fermi_disp_dp_p2b.inc - fdp_train_link lane mask & DPCD link cfg

    ; Compute lmask
    xor edx, edx
    xor eax, eax
    mov r8d, [rsp + 36]         ; nr
    lea r9, [k_dp_lanes]
.lmask_l:
    cmp eax, r8d
    jae .lmask_done
    movzx ecx, byte [r9 + rax]
    mov r10d, 1
    shl r10d, cl
    or edx, r10d
    inc eax
    jmp .lmask_l
.lmask_done:
    or edx, 0x00400000
    mov ecx, edx
    mov rdi, rbx
    lea esi, [r13d + 0x61C130]
    mov edx, 0x004000FF
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x61C034]
    mov edx, 0x80110000
    mov ecx, 0x80000000
    call dp_msk
    mov edi, 100
    call PLT.usleep
    mov ecx, [rsp + 36]         ; nr
    mov eax, 1
    shl eax, cl
    dec eax
    shl eax, 16
    or eax, 1
    cmp dword [rsp + 40], 0
    je .no_ef2
    or eax, 0x4000
.no_ef2:
    mov rdi, rbx
    lea esi, [r13d + 0x61C10C]
    mov edx, 0x001F4001
    mov ecx, eax
    call dp_msk
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 8
    mov ecx, 0x100
    lea r8, [rsp + 20]          ; cfg
    mov r9d, 2
    call PLT.fdp_aux_xfer
    add rsp, 16

include 'fermi_disp_dp_p3.inc'

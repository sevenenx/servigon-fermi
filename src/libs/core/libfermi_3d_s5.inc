.push:
    mov rsi, [rsp + 32]
    mov rdx, r15
    sub rdx, rsi
    shr rdx, 2                  ; n dwords
    mov rdi, [rsp]
    mov rcx, [rbp + 32]         ; gpu_ns*
    test rcx, rcx
    jz .as
    call PLT.fermi_push_raw
    jmp .ret
.as:
    call PLT.fermi_push_raw_async
.ret:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_3d_render

pfunc fermi_3d_read_rgba
    mov ecx, [rsi + OFF_3D_P]
    mov eax, [rsi + OFF_3D_H]
    imul rcx, rax
    mov rsi, [rsi + OFF_3D_FB]
    call PLT.fermi_read
    pret
pendfunc fermi_3d_read_rgba

pic_noexec_stack

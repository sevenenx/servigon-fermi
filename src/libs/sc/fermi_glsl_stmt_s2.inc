; fermi_glsl_stmt_s2.inc (continuation of fermi_glsl_stmt.asm)
.o_mul:
    cmp eax, FT_MULEQ
    jne .o_div
    mov rsi, OP_FMUL
.o_3:
    mov rdi, rbx
    mov edx, r14d
    mov r8d, ecx
    mov ecx, r14d
    call se_dab
    jmp .nx
.o_div:
    cmp eax, FT_DIVEQ
    jne .nx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 28], eax         ; t
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, eax
    mov ecx, [rsp + 24]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r14d
    mov ecx, r14d
    mov r8d, [rsp + 28]
    call se_dab
.nx:
    inc r15d
    jmp .lp
.done:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc st_assign_regs

include 'fermi_glsl_stmt_p2.inc'
include 'fermi_glsl_stmt_p3.inc'
include 'fermi_glsl_stmt_p4.inc'
pic_noexec_stack

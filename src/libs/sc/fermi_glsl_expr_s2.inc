; fermi_glsl_expr_s2.inc (continuation of fermi_glsl_expr.asm)
.sh_ok:
    mov [rsp + 12], ecx
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; ii
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; lo
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax          ; hi
    mov rdi, r12
    mov rsi, OP_F2I_S32
    mov edx, [rsp]
    movzx ecx, byte [r14 + VAL_R]
    call se_ds26
    mov rdi, r12
    mov rsi, OP_SHL
    mov edx, [rsp + 4]
    mov ecx, [rsp]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, r12
    mov rsi, OP_SHR
    mov edx, [rsp + 8]
    mov ecx, [rsp]
    mov r8d, 32
    sub r8d, [rsp + 12]
    call se_dab
    mov rdi, r12
    mov rsi, OP_LDC64
    mov edx, 4
    xor ecx, ecx
    movzx r8d, word [r13 + VAR_SLOT]
    shl r8d, 3
    call se_ldc
    mov rdi, r12
    mov rsi, OP_IADD_CC
    mov edx, 4
    mov ecx, 4
    mov r8d, [rsp + 4]
    call se_dab
    mov rdi, r12
    mov rsi, OP_IADD_X
    mov edx, 5
    mov ecx, 5
    mov r8d, [rsp + 8]
    call se_dab
    xor r15d, r15d
.lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .done
    test r15d, r15d
    jz .ld
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax
    mov rdi, r12
    mov esi, eax
    mov edx, 4
    call se_mov32i
    mov rdi, r12
    mov rsi, OP_IADD_CC
    mov edx, 4
    mov ecx, 4
    mov r8d, [rsp + 16]
    call se_dab
    mov rdi, r12
    mov rsi, OP_IADD_X
    mov edx, 5
    mov ecx, 5
    mov r8d, FSC_RZ
    call se_dab
.ld:
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r15], al
    mov rdi, r12
    mov rsi, OP_LD32
    mov edx, eax
    mov ecx, 4
    xor r8d, r8d
    call se_dab
    inc r15d
    jmp .lp
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_load_ssbo_elem

include 'fermi_glsl_expr_p2.inc'
include 'fermi_glsl_expr_p3.inc'
include 'fermi_glsl_expr_p4.inc'
include 'fermi_glsl_expr_p5.inc'
include 'fermi_glsl_expr_p6.inc'
pic_noexec_stack

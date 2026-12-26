; fermi_glsl_v5_math_s2.inc (continuation of fermi_glsl_v5_math.asm)
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 44], eax         ; zero
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 48], eax         ; nr
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 52], eax         ; out
    mov rdi, rbx
    mov esi, [rsp + 44]
    xor edx, edx
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FNEG
    mov edx, [rsp + 48]
    mov ecx, [rsp + 36]
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 1
    xor ecx, ecx
    mov r8d, r12d
    mov r9d, [rsp + 44]
    call se_setp
    mov rdi, rbx
    mov rsi, OP_SELP
    mov edx, [rsp + 52]
    mov ecx, [rsp + 48]
    mov r8d, [rsp + 36]
    xor r9d, r9d
    call se_dabc
    mov eax, [rsp + 52]
    add rsp, 64
    pop r12
    pop rbx
    pret
pendfunc v5m_atan1

include 'fermi_glsl_v5_math_p2.inc'
include 'fermi_glsl_v5_math_p3.inc'
include 'fermi_glsl_v5_math_p4.inc'
pic_noexec_stack

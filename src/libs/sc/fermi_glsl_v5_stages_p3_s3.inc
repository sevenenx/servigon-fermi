; fermi_glsl_v5_stages_p3_s3.inc (continuation of fermi_glsl_v5_stages_p3.inc)
.gpr_al:
    add eax, 3
    and eax, -4
.gpr_cl:
    cmp eax, 63
    jbe .gpr_st
    mov eax, 63
.gpr_st:
    mov [r14 + PR_GPR], eax
    mov rdi, rbx
    call PLT.free
    xor eax, eax
    jmp .ret
.e2:
    mov r13d, -2
    jmp .ferr
.e3:
    mov r13d, -3
.ferr:
    mov rdi, rbx
    call PLT.free
    mov eax, r13d
    jmp .ret
.e1:
    mov eax, -1
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_compile_compute

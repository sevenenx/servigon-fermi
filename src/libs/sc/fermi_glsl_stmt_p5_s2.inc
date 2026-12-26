; fermi_glsl_stmt_p5_s2.inc (continuation of fermi_glsl_stmt_p5.inc)
.mk_sph:
    cmp r13d, FSC_STAGE_VP
    jne .sph_fp
    mov rdi, rsp
    call sph_write_vp
    jmp .cp_bin
.sph_fp:
    mov rdi, rsp
    mov esi, edx                ; max_vary
    mov edx, [r15 + PR_MRT]
    test edx, edx
    jnz .sf_m
    mov edx, 1
.sf_m:
    call sph_write_fp_mrt
    cmp dword [r15 + PR_FRAGCOORD], 0
    je .sf_d
    or dword [rsp + 20], 0xF0000000
.sf_d:
    cmp dword [r15 + PR_DISCARD], 0
    je .cp_bin
    or dword [rsp], 0x00008000
.cp_bin:
    mov rdi, r15
    mov rsi, rsp
    mov edx, 80
    call PLT.memcpy
    mov rdx, [rbx + CTX_NINSNS]
    shl rdx, 3
    lea rax, [rdx + 80]
    mov [r15 + PR_BYTES], rax
    lea rdi, [r15 + 80]
    lea rsi, [rbx + CTX_INSNS]
    call PLT.memcpy
    mov eax, [rbx + CTX_MAXR]
    cmp eax, 20
    jae .gpr_al
    mov eax, 20
    jmp .gpr_cl
.gpr_al:
    add eax, 3
    and eax, -4
.gpr_cl:
    cmp eax, 63
    jbe .gpr_st
    mov eax, 63
.gpr_st:
    mov [r15 + PR_GPR], eax
    mov rdi, rbx
    call PLT.free
    xor eax, eax
    jmp .ret
.e2:
    mov r14d, -2
    jmp .free_err
.e3:
    mov r14d, -3
.free_err:
    mov rdi, rbx
    call PLT.free
    mov eax, r14d
    jmp .ret
.e1:
    mov eax, -1
.ret:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_compile_glsl

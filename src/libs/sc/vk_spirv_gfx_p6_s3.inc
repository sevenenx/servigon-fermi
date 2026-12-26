; vk_spirv_gfx_p6_s3.inc (continuation of vk_spirv_gfx_p6.inc)
.do_gtex:
    cmp r15d, 5
    jb .p2_nx
    mov esi, [r12 + r14 * 4 + 8]
    cmp esi, SG_MAX_ID
    jae .p2_nx
    mov r8d, SG_MAX_ID
    cmp eax, 89
    jne .gt_go
    cmp r15d, 6
    jb .gt_go
    mov r8d, [r12 + r14 * 4 + 20]
.gt_go:
    mov rdi, rbx
    mov edx, [r12 + r14 * 4 + 12]
    mov ecx, [r12 + r14 * 4 + 16]
    call sg_do_tex
    jmp .p2_nx
.g12:
    cmp eax, 12
    jne .p2_nx
    cmp r15d, 6
    jb .p2_nx
    mov esi, [r12 + r14 * 4 + 8]
    cmp esi, SG_MAX_ID
    jae .p2_nx
    mov r8d, SG_MAX_ID
    cmp r15d, 7
    jb .g12_go
    mov r8d, [r12 + r14 * 4 + 24]
.g12_go:
    mov rdi, rbx
    mov edx, [r12 + r14 * 4 + 16]
    mov ecx, [r12 + r14 * 4 + 20]
    call sg_do_ext
.p2_nx:
    add r14, r15
    jmp .p2_lp
.p2_end:
    mov rdi, rbx
    mov rsi, OP_EXIT
    call sg_emit_f
    cmp dword [rbx + GF_STAGE], FSC_STAGE_VP
    jne .sph_fp
    lea rdi, [rbx + GF_SPH]
    mov esi, [rbx + GF_MAXIN]
    test esi, esi
    jnz .mi_ok
    mov esi, 1
.mi_ok:
    mov edx, [rbx + GF_MAXOUT]
    call sph_write_vp
    jmp .cp_out
.sph_fp:
    lea rdi, [rbx + GF_SPH]
    mov esi, [rbx + GF_MAXIN]
    call sph_write_fp
    cmp dword [rbx + GF_USEFC], 0
    je .cp_out
    or dword [rbx + GF_SPH + 20], 0xF0000000
.cp_out:
    mov r12, [rbx + GF_OUT]
    mov rdi, r12
    lea rsi, [rbx + GF_SPH]
    mov edx, 80
    call PLT.memcpy
    mov rdx, [rbx + GF_N]
    shl rdx, 3
    lea rax, [rdx + 80]
    mov [r12 + PR_BYTES], rax
    lea rdi, [r12 + 80]
    lea rsi, [rbx + GF_INS]
    call PLT.memcpy
    mov eax, [rbx + GF_NEXTR]
    cmp eax, 20
    jae .gr_al
    mov eax, 20
    jmp .gr_cl
.gr_al:
    add eax, 3
    and eax, -4
.gr_cl:
    cmp eax, 63
    jbe .gr_st
    mov eax, 63
.gr_st:
    mov [r12 + PR_GPR], eax
.ok_free:
    xor r12d, r12d
    jmp .free_all
.e1:
    mov r12d, -1
.free_all:
    mov rdi, [rbx + GF_IDS]
    call PLT.free
    mov rdi, [rbx + GF_STYS]
    call PLT.free
    mov rdi, rbx
    call PLT.free
    mov eax, r12d
    jmp .ret
.e0:
    mov eax, -1
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_compile_spirv_gfx

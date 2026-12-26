; vk_spirv_gfx_p3_s3.inc (continuation of vk_spirv_gfx_p3.inc)
.s0_d:
    mov [r10 + SGID_DIM], al
    mov al, [rbx + GF_TYDEP + rdx]
    mov [r10 + SGID_DEP], al
    jmp .p1_nx
.p1_61:
    cmp eax, 61
    je .ho
    cmp eax, 62
    jne .p1_nx
.ho:
    mov dword [rbx + GF_HASOPS], 1
.p1_nx:
    mov r14, rcx
    jmp .p1_lp
.p1_end:
    cmp dword [rbx + GF_HASOPS], 0
    jnz .p2_start
    mov rdx, [rbx + GF_OUT]
    mov qword [rdx + PR_BYTES], 0
    mov dword [rdx + PR_GPR], 32
    jmp .ok_free
.p2_start:
    xor eax, eax
    cmp dword [rbx + GF_STAGE], FSC_STAGE_FP
    jne .nr_st
    mov eax, 4
.nr_st:
    mov [rbx + GF_NEXTR], eax
    mov dword [rbx + GF_WREG], 0
    cmp dword [rbx + GF_STAGE], FSC_STAGE_FP
    jne .p2_loop0
    mov rdi, rbx
    call sg_reg_f
    mov [rbx + GF_WREG], eax
    mov rdi, OP_IPA_PASS
    mov esi, eax
    mov edx, 0x7C
    xor ecx, ecx
    call sp_attr
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MUFU
    mov esi, [rbx + GF_WREG]
    mov edx, esi
    mov ecx, 4
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
.p2_loop0:
    mov r14, 5

; =============================================================================
; fermi_glsl_stmt_p4.inc - st_emit_prologue, fsc_emit_epilogue, fsc_compile_glsl
; =============================================================================

; void st_emit_prologue(fsc_glsl_ctx_t *c=rdi)
plfunc st_emit_prologue
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_VP
    jne .fp
    xor r12d, r12d
.vp_p:
    cmp r12d, 4
    jge .vp_v0
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rbx + CTX_POSR + r12], al
    inc r12d
    jmp .vp_p
.vp_v0:
    xor r12d, r12d
.vp_vlp:
    cmp r12d, [rbx + CTX_NVARS]
    jae .done
    imul r13, r12, SZ_VAR
    lea r13, [rbx + CTX_VARS + r13]
    movzx eax, byte [r13 + VAR_KIND]
    cmp eax, FSC_VK_ATTR
    jne .vp_cv
    movzx r14d, word [r13 + VAR_SLOT]
    shl r14d, 4
    add r14d, 0x80
    xor r15d, r15d
.vp_al:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .vp_nx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r13 + VAR_REGS + r15], al
    mov rdi, rbx
    mov rsi, OP_ALD32
    mov edx, eax
    lea ecx, [r14 + r15 * 4]
    xor r8d, r8d
    call se_attr
    inc r15d
    jmp .vp_al
.vp_cv:
    cmp eax, FSC_VK_VARY
    jne .vp_nx
    xor r15d, r15d
.vp_vl:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .vp_nx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r13 + VAR_REGS + r15], al
    inc r15d
    jmp .vp_vl
.vp_nx:
    inc r12d
    jmp .vp_vlp
.fp:
    mov rax, [rbx + CTX_OUT]
    mov r14d, 1
    cmp dword [rax + PR_MRT], 1
    jbe .fp_rt0
    mov r14d, 4
.fp_rt0:
    xor r12d, r12d              ; rt = 0
.fp_rt:
    cmp r12d, r14d
    jge .fp_col
    xor r15d, r15d
.fp_ri:
    cmp r15d, 4
    jge .fp_rnx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    lea ecx, [r12 * 4 + r15]
    mov [rbx + CTX_MRTR + rcx], al
    inc r15d
    jmp .fp_ri
.fp_rnx:
    inc r12d
    jmp .fp_rt
.fp_col:
    mov eax, [rbx + CTX_MRTR]
    mov [rbx + CTX_COLR], eax
    xor r12d, r12d
.fp_out:
    cmp r12d, [rbx + CTX_NVARS]
    jae .fp_w
    imul r13, r12, SZ_VAR
    lea r13, [rbx + CTX_VARS + r13]
    cmp byte [r13 + VAR_KIND], FSC_VK_OUT
    jne .fp_onx
    movzx eax, word [r13 + VAR_SLOT]
    cmp eax, 4
    jae .fp_onx
    shl eax, 2
    mov edx, [rbx + CTX_MRTR + rax]
    mov [r13 + VAR_REGS], edx
.fp_onx:
    inc r12d
    jmp .fp_out
.fp_w:
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rbx + CTX_WREG], eax
    mov rdi, rbx
    mov rsi, OP_IPA_PASS
    mov edx, eax
    mov ecx, 0x7C
    xor r8d, r8d
    call se_attr
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rbx + CTX_WREG]
    mov ecx, edx
    mov r8d, 4
    call se_dab
    xor r12d, r12d
.fp_vlp:
    cmp r12d, [rbx + CTX_NVARS]
    jae .done
    imul r13, r12, SZ_VAR
    lea r13, [rbx + CTX_VARS + r13]
    cmp byte [r13 + VAR_KIND], FSC_VK_VARY
    jne .fp_vnx
    movzx r14d, word [r13 + VAR_SLOT]
    shl r14d, 4
    add r14d, 0x80
    xor r15d, r15d
.fp_vi:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .fp_vnx
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r13 + VAR_REGS + r15], al
    mov rdi, rbx
    mov rsi, OP_IPA_MUL
    mov edx, eax
    lea ecx, [r14 + r15 * 4]
    mov r8d, [rbx + CTX_WREG]
    call se_attr
    inc r15d
    jmp .fp_vi
.fp_vnx:
    inc r12d
    jmp .fp_vlp
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc st_emit_prologue

include 'fermi_glsl_stmt_p5.inc'

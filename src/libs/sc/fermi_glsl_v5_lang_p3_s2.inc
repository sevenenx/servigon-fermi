; fermi_glsl_v5_lang_p3_s2.inc (continuation of fermi_glsl_v5_lang_p3.inc)
.cb_lp:
    movzx eax, byte [r12 + FN_NPARAMS]
    cmp r13d, eax
    jge .rst
    cmp r13d, [rsp + 276]
    jge .rst
    cmp byte [r12 + FN_PQUAL + r13], 0
    je .cb_nx
    mov r14, [rsp + 160 + r13 * 8]
    test r14, r14
    jz .cb_nx
    mov rax, r13
    shl rax, 5
    add rax, [rsp + 224]        ; arg_names[i]
    cmp byte [rax], 0
    je .cb_nx
    mov rdi, rbx
    mov rsi, rax
    call PLT.fsc_find_var
    test rax, rax
    jz .cb_nx
    mov r15, rax                ; cv
    xor ecx, ecx
    mov [rsp + 280], ecx
.cb_k:
    mov ecx, [rsp + 280]
    movzx eax, byte [r15 + VAR_TYPE]
    cmp ecx, eax
    jge .cb_nx
    mov rdi, rbx
    mov rsi, OP_MOV
    movzx edx, byte [r15 + VAR_REGS + rcx]
    movzx ecx, byte [r14 + VAR_REGS + rcx]
    call se_ds26
    inc dword [rsp + 280]
    jmp .cb_k
.cb_nx:
    inc r13d
    jmp .cb_lp
.rst:
    mov rdi, [rsp + 232]
    lea rsi, [rbx + CTX_FNRET]
    mov edx, SZ_VAL
    call PLT.memcpy
    mov eax, [rsp + 264]
    mov [rbx + CTX_NVARS], eax
    mov eax, [rsp + 268]
    mov [rbx + CTX_INFN], eax
    mov eax, [rsp + 272]
    mov [rbx + CTX_NFNRET], eax
    lea rdi, [rbx + CTX_FNRET]
    lea rsi, [rsp + 128]
    mov edx, SZ_VAL
    call PLT.memcpy
    lea rdi, [rbx + CTX_FNPATCH]
    lea rsi, [rsp + 64]
    mov edx, 64
    call PLT.memcpy
    mov rax, [rsp + 208]
    mov [rbx + CTX_P], rax
    mov eax, [rsp + 256]
    mov [rbx + CTX_TOK], eax
    mov eax, [rsp + 260]
    mov [rbx + CTX_NUM], eax
    lea rdi, [rbx + CTX_ID]
    mov rsi, rsp
    mov edx, 64
    call PLT.memcpy
    mov eax, 1
    jmp .ret
.ret0:
    xor eax, eax
.ret:
    add rsp, 296
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_call_fn

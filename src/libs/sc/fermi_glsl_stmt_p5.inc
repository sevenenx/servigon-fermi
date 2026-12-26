; =============================================================================
; fermi_glsl_stmt_p5.inc - fsc_emit_epilogue & fsc_compile_glsl
; =============================================================================

; void fsc_emit_epilogue(fsc_glsl_ctx_t *c=rdi)
pfunc fsc_emit_epilogue
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    cmp dword [rbx + CTX_STAGE], FSC_STAGE_VP
    jne .ex
    xor r12d, r12d
.p_lp:
    cmp r12d, 4
    jge .v_init
    mov rdi, rbx
    mov rsi, OP_AST32
    xor edx, edx
    lea ecx, [0x70 + r12 * 4]
    movzx r8d, byte [rbx + CTX_POSR + r12]
    call se_attr
    inc r12d
    jmp .p_lp
.v_init:
    xor r12d, r12d
.v_lp:
    cmp r12d, [rbx + CTX_NVARS]
    jae .ex
    imul r13, r12, SZ_VAR
    lea r13, [rbx + CTX_VARS + r13]
    cmp byte [r13 + VAR_KIND], FSC_VK_VARY
    jne .v_nx
    movzx r14d, word [r13 + VAR_SLOT]
    shl r14d, 4
    add r14d, 0x80
    xor r15d, r15d
.vk_lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r15d, eax
    jge .v_nx
    mov rdi, rbx
    mov rsi, OP_AST32
    xor edx, edx
    lea ecx, [r14 + r15 * 4]
    movzx r8d, byte [r13 + VAR_REGS + r15]
    call se_attr
    inc r15d
    jmp .vk_lp
.v_nx:
    inc r12d
    jmp .v_lp
.ex:
    mov rdi, rbx
    mov rsi, OP_EXIT
    call PLT.fsc_emit
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_emit_epilogue

; int fsc_compile_glsl(src=rdi, stage=esi, vp_ref=rdx, out=rcx)
pfunc fsc_compile_glsl
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88                 ; [rsp]=sph[20] (80B)
    test rdi, rdi
    jz .e1
    test rcx, rcx
    jz .e1
    cmp esi, FSC_STAGE_COMP
    je .v5_st
    cmp esi, FSC_STAGE_GP
    je .v5_st
    cmp esi, FSC_STAGE_TCS
    je .v5_st
    cmp esi, FSC_STAGE_TES
    jne .chk_vf
.v5_st:
    mov rdx, rcx
    call PLT.fsc_v5_compile_compute
    jmp .ret
.chk_vf:
    cmp esi, FSC_STAGE_VP
    je .ok_st
    cmp esi, FSC_STAGE_FP
    jne .e1
.ok_st:
    mov r12, rdi                ; src
    mov r13d, esi               ; stage
    mov r14, rdx                ; vp_ref
    mov r15, rcx                ; out
    mov rdi, r15
    xor esi, esi
    mov edx, SZ_PROG
    call PLT.memset
    mov [r15 + PR_STAGE], r13d
    mov edi, 1
    mov esi, SZ_CTX
    call PLT.calloc
    test rax, rax
    jz .e1
    mov rbx, rax                ; c
    mov [rbx + CTX_P], r12
    mov [rbx + CTX_STAGE], r13d
    mov [rbx + CTX_OUT], r15
    mov [rbx + CTX_VPREF], r14
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    call PLT.fsc_parse_globals
    test eax, eax
    jnz .e2
    cmp dword [rbx + CTX_ERR], 0
    jne .e2
.sk_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_LBRC
    je .got_b
    cmp eax, FT_EOF
    je .e3
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .sk_lp
.got_b:
    mov rdi, r12
    lea rsi, [k_st_glfd]
    call PLT.strstr
    test rax, rax
    jz .prol
    or dword [r15 + PR_MRT], 0xF
.prol:
    mov rdi, rbx
    call st_emit_prologue
    mov rdi, rbx
    call fsc_parse_stmt
    mov rdi, rbx
    call fsc_emit_epilogue
    mov r14d, [rbx + CTX_ERR]
    test r14d, r14d
    jnz .free_err
    ; Compute max_attr & max_vary
    mov esi, [r15 + PR_NATTRS]
    test esi, esi
    jnz .ma_lp0
    mov esi, 1
.ma_lp0:
    xor ecx, ecx
.ma_lp:
    cmp ecx, [r15 + PR_NATTRS]
    jae .mv_init
    imul rax, rcx, SZ_VAR
    movzx edx, word [r15 + PR_ATTRS + rax + VAR_SLOT]
    inc edx
    cmp edx, esi
    cmova esi, edx
    inc ecx
    jmp .ma_lp
.mv_init:
    mov edx, [r15 + PR_NVARYS]
    xor ecx, ecx
.mv_lp:
    cmp ecx, [r15 + PR_NVARYS]
    jae .mk_sph
    imul rax, rcx, SZ_VAR
    movzx r8d, word [r15 + PR_VARYS + rax + VAR_SLOT]
    inc r8d
    cmp r8d, edx
    cmova edx, r8d
    inc ecx
    jmp .mv_lp

include 'fermi_glsl_stmt_p5_s2.inc'

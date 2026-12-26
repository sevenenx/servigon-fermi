; fermi_glsl_v5_stages_p3_s2.inc (continuation of fermi_glsl_v5_stages_p3.inc)
; int fsc_v5_compile_compute(src=rdi, stage=esi, out=rdx)
pfunc fsc_v5_compile_compute
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi                ; src
    mov r13d, esi               ; stage
    mov r14, rdx                ; out
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_PROG
    call PLT.memset
    mov [r14 + PR_STAGE], r13d
    mov edi, 1
    mov esi, SZ_CTX
    call PLT.calloc
    test rax, rax
    jz .e1
    mov rbx, rax                ; c
    mov [rbx + CTX_P], r12
    mov [rbx + CTX_STAGE], r13d
    mov [rbx + CTX_OUT], r14
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    call st5_parse_comp_globals
    test eax, eax
    jnz .e2
    cmp dword [rbx + CTX_ERR], 0
    jne .e2
.sk_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_LBRC
    je .prol
    cmp eax, FT_EOF
    je .e3
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .sk_lp
.prol:
    mov dword [rbx + CTX_NEXTR], 10
    mov dword [rbx + CTX_MAXR], 10
    mov rdi, rbx
    mov rsi, OP_S2R
    xor edx, edx
    mov ecx, 0x25
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_S2R
    mov edx, 1
    mov ecx, 0x29
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_S2R
    mov edx, 2
    mov ecx, 0x21
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_I2F_S32
    mov edx, 7
    mov ecx, 2
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_I2F_S32
    mov edx, 8
    xor ecx, ecx
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_IMAD
    xor edx, edx
    xor ecx, ecx
    mov r8d, 1
    mov r9d, 2
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_I2F_S32
    mov edx, 6
    xor ecx, ecx
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_LDC32
    mov edx, 1
    xor ecx, ecx
    mov r8d, 64
    call se_ldc
    mov rdi, rbx
    mov rsi, OP_ISETP
    mov edx, 6
    xor ecx, ecx
    xor r8d, r8d
    mov r9d, 1
    call se_setp
    mov rdi, rbx
    mov rsi, OP_EXIT_P
    call PLT.fsc_emit
    mov rdi, rbx
    call PLT.fsc_lex_next       ; enter '{'
.blp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .epil
    cmp eax, FT_EOF
    je .epil
    cmp dword [rbx + CTX_ERR], 0
    jne .epil
    cmp eax, FT_ID
    jne .p_st
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_bar]
    call PLT.strcmp
    test eax, eax
    jnz .c_ssbo
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .b_rp
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_rp:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .b_sm
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_sm:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .b_em
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_em:
    cmp dword [r14 + PR_SHMEM], 256
    jae .b_em2
    mov dword [r14 + PR_SHMEM], 256
.b_em2:
    mov rdi, rbx
    mov rsi, OP_BAR_SYNC
    call PLT.fsc_emit
    jmp .blp
.c_ssbo:
    mov rdi, rbx
    lea rsi, [rbx + CTX_ID]
    call PLT.fsc_find_var
    test rax, rax
    jz .p_st
    cmp byte [rax + VAR_KIND], FSC_VK_SSBO
    jne .p_st
    push rax
    sub rsp, 8
    mov rdi, rbx
    call PLT.fsc_lex_next
    add rsp, 8
    pop rsi
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .p_st
    mov rdi, rbx
    call st5_comp_parse_ssbo_write
    jmp .blp
.p_st:
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    jmp .blp
.epil:
    mov rdi, rbx
    mov rsi, OP_MEMBAR_SYS
    call PLT.fsc_emit
    mov rdi, rbx
    mov rsi, OP_EXIT
    call PLT.fsc_emit
    mov r13d, [rbx + CTX_ERR]
    test r13d, r13d
    jnz .ferr
    mov rdx, [rbx + CTX_NINSNS]
    shl rdx, 3
    mov [r14 + PR_BYTES], rdx
    mov rdi, r14
    lea rsi, [rbx + CTX_INSNS]
    call PLT.memcpy
    mov eax, [rbx + CTX_MAXR]
    cmp eax, 24
    jae .gpr_al
    mov eax, 24
    jmp .gpr_cl

include 'fermi_glsl_v5_stages_p3_s3.inc'

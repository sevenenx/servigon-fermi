; fermi_glsl_v5_stages_p2_s2.inc (continuation of fermi_glsl_v5_stages_p2.inc)
.b_sl:
    mov [rsp + 64 + VAR_SLOT], cx
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NSSBOS], eax
    lea rdi, [r12 + PR_SSBOS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .b_sk
    imul rdx, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea rdi, [rbx + CTX_VARS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
.b_sk:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .b_rb
    cmp eax, FT_EOF
    je .lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .b_sk
.b_rb:
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .b_sm
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_sm:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp
.c_sh:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_shared]
    call PLT.strcmp
    test eax, eax
    jnz .c_un
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .sh_sk
    mov rdi, rbx
    call PLT.fsc_lex_next
    cvttss2si eax, dword [rbx + CTX_NUM]
    shl eax, 2
    add [r12 + PR_SHMEM], eax
.sh_sk:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_SEMI
    je .sh_s
    cmp eax, FT_EOF
    je .lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .sh_sk
.sh_s:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp
.c_un:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_unif]
    call PLT.strcmp
    test eax, eax
    jnz .c_vd
    mov rdi, rbx
    call PLT.fsc_lex_next
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
    mov r13d, eax               ; ty
    mov rdi, rbx
    call PLT.fsc_lex_next
    test r13d, r13d
    jz .un_sk
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .un_sk
    cmp dword [r12 + PR_NUNIFS], 32
    jae .un_sk
    lea rdi, [rsp + 64]
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    lea rdi, [rsp + 64]
    lea rsi, [rbx + CTX_ID]
    call st5_cpy31
    mov byte [rsp + 64 + VAR_KIND], FSC_VK_UNIF
    mov [rsp + 64 + VAR_TYPE], r13b
    mov eax, 16
    cmp r13d, FSC_TY_MAT4
    cmovne eax, r13d            ; nfl
    mov ecx, 16
    mov edx, 4
    cmp eax, 4
    cmovb ecx, edx              ; al
    mov r14d, [r12 + PR_CB0]
    lea edx, [rcx - 1]
    add r14d, edx
    not edx
    and r14d, edx               ; off
    mov [rsp + 64 + VAR_SLOT], r14w
    lea edx, [r14 + rax * 4]
    mov [r12 + PR_CB0], edx
    mov eax, [r12 + PR_NUNIFS]
    imul rdx, rax, SZ_VAR
    inc eax
    mov [r12 + PR_NUNIFS], eax
    lea rdi, [r12 + PR_UNIFS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .un_sk
    imul rdx, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea rdi, [rbx + CTX_VARS + rdx]
    lea rsi, [rsp + 64]
    mov rcx, SZ_VAR
    rep movsb
.un_sk:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_SEMI
    je .un_s
    cmp eax, FT_EOF
    je .lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .un_sk
.un_s:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp
.c_vd:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_void]
    call PLT.strcmp
    test eax, eax
    jnz .c_rty
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .vd_f
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_main]
    call PLT.strcmp
    test eax, eax
    jz .ok
.vd_f:
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .c_rty
    mov rdi, rbx
    xor esi, esi
    mov rdx, rsp
    call PLT.fsc_v5_parse_fn_def
    jmp .lp

include 'fermi_glsl_v5_stages_p2_s3.inc'

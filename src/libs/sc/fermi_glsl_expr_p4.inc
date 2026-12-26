; =============================================================================
; fermi_glsl_expr_p4.inc - ex_parse_primary (part 2: builtins, structs, vars)
; =============================================================================

.not_call:
    mov rdi, rsp
    lea rsi, [k_e_true]
    call PLT.strcmp
    test eax, eax
    jz .is_bool
    mov rdi, rsp
    lea rsi, [k_e_false]
    call PLT.strcmp
    test eax, eax
    jnz .c_fc
.is_bool:
    xor edx, edx
    cmp byte [rsp], 't'
    jne .b_mk
    mov edx, F32_ONE
.b_mk:
    mov rdi, rbx
    mov rsi, r12
    call ex_make_const
    jmp .done
.c_fc:
    mov rdi, rsp
    lea rsi, [k_e_fragc]
    call PLT.strcmp
    test eax, eax
    jnz .c_ivid
    mov rax, [r12 + CTX_OUT]
    mov dword [rax + PR_FRAGCOORD], 1
    mov byte [rbx + VAL_TYPE], 4
    xor r13d, r13d
.fc_lp:
    cmp r13d, 4
    jge .done
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r13], al
    mov rdi, r12
    mov rsi, OP_IPA_PASS
    mov edx, eax
    lea ecx, [0x70 + r13 * 4]
    xor r8d, r8d
    call se_attr
    inc r13d
    jmp .fc_lp
.c_ivid:
    mov rdi, rsp
    lea rsi, [k_e_instid]
    call PLT.strcmp
    test eax, eax
    jz .do_iv
    mov rdi, rsp
    lea rsi, [k_e_vtxid]
    call PLT.strcmp
    test eax, eax
    jnz .c_gid
.do_iv:
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov r13d, eax               ; raw
    mov byte [rbx + VAL_TYPE], 1
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R], al
    mov ecx, 0x2F4
    cmp byte [rsp + 3], 'I'
    jne .iv_o
    mov ecx, 0x2F8
.iv_o:
    mov rdi, r12
    mov rsi, OP_ALD32
    mov edx, r13d
    xor r8d, r8d
    call se_attr
    mov rdi, r12
    mov rsi, OP_I2F_S32
    movzx edx, byte [rbx + VAL_R]
    mov ecx, r13d
    call se_ds26
    jmp .done
.c_gid:
    mov rdi, rsp
    lea rsi, [k_e_gid]
    call PLT.strcmp
    test eax, eax
    jz .do_gid
    mov rdi, rsp
    lea rsi, [k_e_lid]
    call PLT.strcmp
    test eax, eax
    jz .do_gid
    mov rdi, rsp
    lea rsi, [k_e_wgid]
    call PLT.strcmp
    test eax, eax
    jnz .c_sdot
.do_gid:
    mov byte [rbx + VAL_TYPE], 3
    mov al, 6
    cmp byte [rsp + 3], 'G'
    je .gd_s
    mov al, 7
    cmp byte [rsp + 3], 'L'
    je .gd_s
    mov al, 8
.gd_s:
    mov [rbx + VAL_R], al
    mov byte [rbx + VAL_R + 1], FSC_RZ
    mov byte [rbx + VAL_R + 2], FSC_RZ
    jmp .done
.c_sdot:
    cmp dword [r12 + CTX_TOK], FT_DOT
    jne .c_var
    mov rax, [r12 + CTX_P]
    mov [rsp + 560], rax
    mov eax, [r12 + CTX_TOK]
    mov [rsp + 552], eax
    lea rdi, [rsp + 424]
    lea rsi, [r12 + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, r12
    call PLT.fsc_lex_next
    cmp dword [r12 + CTX_TOK], FT_ID
    jne .dot_rst
    lea rdi, [rsp + 488]
    mov esi, 32
    lea rdx, [k_fmt_sf]
    mov rcx, rsp
    lea r8, [r12 + CTX_ID]
    xor eax, eax
    call PLT.snprintf
    mov rdi, r12
    lea rsi, [rsp + 488]
    call PLT.fsc_find_var
    test rax, rax
    jz .dot_rst
    mov r13, rax
    mov rdi, r12
    call PLT.fsc_lex_next
    movzx ecx, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], cl
    xor edx, edx
.sv_lp:
    cmp edx, ecx
    jge .done
    mov al, [r13 + VAR_REGS + rdx]
    mov [rbx + VAL_R + rdx], al
    inc edx
    jmp .sv_lp
.dot_rst:
    mov rax, [rsp + 560]
    mov [r12 + CTX_P], rax
    mov eax, [rsp + 552]
    mov [r12 + CTX_TOK], eax
    lea rdi, [r12 + CTX_ID]
    lea rsi, [rsp + 424]
    mov edx, 64
    call PLT.memcpy
.c_var:
    mov rdi, r12
    mov rsi, rsp
    call PLT.fsc_find_var
    mov r13, rax
    test r13, r13
    jnz .have_v
    cmp dword [r12 + CTX_TOK], FT_LBRK
    jne .e22

include 'fermi_glsl_expr_p4_s2.inc'

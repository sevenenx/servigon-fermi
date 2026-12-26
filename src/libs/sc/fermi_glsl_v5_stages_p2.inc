; =============================================================================
; fermi_glsl_v5_stages_p2.inc - st5_parse_comp_globals
; =============================================================================

; int st5_parse_comp_globals(fsc_glsl_ctx_t *c=rdi)
plfunc st5_parse_comp_globals
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 152B (odd 5 pushes -> 152%16==8):
    ; [rsp+0..63]=fnm[64]/k[32], [rsp+64..105]=v(42B), [rsp+112]=bind, [rsp+116]=ty/val
    sub rsp, 152
    mov rbx, rdi
    mov r12, [rbx + CTX_OUT]
    mov dword [r12 + PR_LX], 64
    mov dword [r12 + PR_LY], 1
    mov dword [r12 + PR_LZ], 1
    mov dword [r12 + PR_CB0], 68
.lp:
    cmp dword [rbx + CTX_TOK], FT_EOF
    je .ok
    cmp dword [rbx + CTX_ERR], 0
    jne .ok
    mov dword [rsp + 112], -1   ; bind = -1
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_st
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_layout]
    call PLT.strcmp
    test eax, eax
    jnz .c_st
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .ly_lp
    mov rdi, rbx
    call PLT.fsc_lex_next
.ly_lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RPAR
    je .ly_end
    cmp eax, FT_EOF
    je .ly_end
    cmp eax, FT_ID
    jne .ly_nx
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    call st5_cpy31
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_EQ
    jne .ly_lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    cvttss2si r13d, dword [rbx + CTX_NUM]
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rsp
    lea rsi, [k_5_lsx]
    call PLT.strcmp
    test eax, eax
    jnz .ly_y
    mov [r12 + PR_LX], r13d
    jmp .ly_lp
.ly_y:
    mov rdi, rsp
    lea rsi, [k_5_lsy]
    call PLT.strcmp
    test eax, eax
    jnz .ly_z
    mov [r12 + PR_LY], r13d
    jmp .ly_lp
.ly_z:
    mov rdi, rsp
    lea rsi, [k_5_lsz]
    call PLT.strcmp
    test eax, eax
    jnz .ly_b
    mov [r12 + PR_LZ], r13d
    jmp .ly_lp
.ly_b:
    mov rdi, rsp
    lea rsi, [k_5_bind]
    call PLT.strcmp
    test eax, eax
    jnz .ly_mv
    mov [rsp + 112], r13d
    jmp .ly_lp
.ly_mv:
    mov rdi, rsp
    lea rsi, [k_5_maxv]
    call PLT.strcmp
    test eax, eax
    jz .ly_setmv
    mov rdi, rsp
    lea rsi, [k_5_verts]
    call PLT.strcmp
    test eax, eax
    jnz .ly_lp
.ly_setmv:
    mov [r12 + PR_GSMV], r13d
    jmp .ly_lp
.ly_nx:
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .ly_lp
.ly_end:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .c_st
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_st:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .nx_tok
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_struct]
    call PLT.strcmp
    test eax, eax
    jnz .c_buf
    mov rdi, rbx
    call PLT.fsc_v5_parse_struct
    jmp .lp
.c_buf:
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_5_buffer]
    call PLT.strcmp
    test eax, eax
    jnz .c_sh
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .b_lb
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_lb:
    cmp dword [rbx + CTX_TOK], FT_LBRC
    jne .b_ty
    mov rdi, rbx
    call PLT.fsc_lex_next
.b_ty:
    mov r13d, FSC_TY_FLOAT
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .b_ty2
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
    mov r13d, eax
.b_ty2:
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .b_sk
    cmp dword [r12 + PR_NSSBOS], 8
    jae .b_sk
    lea rdi, [rsp + 64]
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    lea rdi, [rsp + 64]
    lea rsi, [rbx + CTX_ID]
    call st5_cpy31
    mov byte [rsp + 64 + VAR_KIND], FSC_VK_SSBO
    mov [rsp + 64 + VAR_TYPE], r13b
    mov eax, [r12 + PR_NSSBOS]
    mov ecx, [rsp + 112]
    test ecx, ecx
    jns .b_sl
    mov ecx, eax

include 'fermi_glsl_v5_stages_p2_s2.inc'

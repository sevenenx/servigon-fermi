; =============================================================================
; fermi_glsl_stmt_p3.inc - fsc_parse_stmt (part 2: call, inc/dec, assign)
; =============================================================================

.c_idstmt:
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .e33
    mov qword [rsp + 456], 0    ; mask[8] = {0}
    mov dword [rsp + 528], -1   ; arr_idx = -1
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .c_lbrk
    ; Function call statement
    mov rdi, rbx
    call PLT.fsc_lex_next
    lea rdi, [rsp + 232]
    xor esi, esi
    mov edx, 192
    call PLT.memset
    xor r12d, r12d              ; na = 0
    cmp dword [rbx + CTX_TOK], FT_RPAR
    je .fc_end
.fc_lp:
    cmp r12d, 6
    jge .fc_end
    cmp dword [rbx + CTX_ERR], 0
    jne .fc_end
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .fc_ex
    mov eax, r12d
    shl eax, 5
    lea rdi, [rsp + 232 + rax]
    lea rsi, [rbx + CTX_ID]
    mov edx, 31
    call st_cpy_lim
.fc_ex:
    imul rax, r12, SZ_VAL
    lea rdi, [rsp + 64 + rax]
    mov rsi, rbx
    call PLT.fsc_parse_expr
    inc r12d
    cmp dword [rbx + CTX_TOK], FT_COMMA
    jne .fc_end
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .fc_lp
.fc_end:
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .fc_call
    mov rdi, rbx
    call PLT.fsc_lex_next
.fc_call:
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [rsp + 64]
    lea rcx, [rsp + 232]
    mov r8d, r12d
    lea r9, [rsp + 424]
    call PLT.fsc_v5_call_fn
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done
.c_lbrk:
    cmp dword [rbx + CTX_TOK], FT_LBRK
    jne .c_dot
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_NUM
    jne .lb_r
    cvttss2si eax, dword [rbx + CTX_NUM]
    mov [rsp + 528], eax        ; arr_idx
    mov rdi, rbx
    call PLT.fsc_lex_next
.lb_r:
    cmp dword [rbx + CTX_TOK], FT_RBRK
    jne .c_dot
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_dot:
    cmp dword [rbx + CTX_TOK], FT_DOT
    jne .c_inc
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_inc
    lea rdi, [rsp + 464]
    mov esi, 32
    lea rdx, [k_st_fmt_sf]
    mov rcx, rsp
    lea r8, [rbx + CTX_ID]
    xor eax, eax
    call PLT.snprintf
    mov rdi, rbx
    lea rsi, [rsp + 464]
    call PLT.fsc_find_var
    test rax, rax
    jz .dot_sw
    mov rdi, rsp
    lea rsi, [rsp + 464]
    mov edx, 63
    call st_cpy_lim
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_DOT
    jne .c_inc
    mov rdi, rbx
    call PLT.fsc_lex_next
    lea rdi, [rsp + 456]
    lea rsi, [rbx + CTX_ID]
    mov edx, 4
    call st_cpy_lim
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .c_inc
.dot_sw:
    lea rdi, [rsp + 456]
    lea rsi, [rbx + CTX_ID]
    mov edx, 4
    call st_cpy_lim
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_inc:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_INC
    je .do_inc
    cmp eax, FT_DEC
    jne .c_op
.do_inc:
    xor r12d, r12d
    cmp eax, FT_INC
    sete r12b                   ; inc flag
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    mov rsi, rsp
    call PLT.fsc_find_var
    test rax, rax
    jz .e32
    mov r13, rax
    mov r14d, [rbx + CTX_NEXTR] ; save_r
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r15d, eax               ; one
    mov rdi, rbx
    mov esi, r15d
    mov edx, F32_ONE
    call se_mov32i
    mov rsi, OP_FSUB
    mov rax, OP_FADD
    test r12d, r12d
    cmovnz rsi, rax
    mov rdi, rbx
    movzx edx, byte [r13 + VAR_REGS]
    mov ecx, edx
    mov r8d, r15d
    call se_dab
    mov [rbx + CTX_NEXTR], r14d
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .done
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .done

include 'fermi_glsl_stmt_p3_s2.inc'

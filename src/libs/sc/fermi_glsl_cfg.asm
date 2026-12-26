; =============================================================================
; fermi_glsl_cfg.asm - Real sm_21 Structured Control Flow (SSY/PBK/BRA/BRK/KIL)
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn memcpy
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_lex_next
extrn fsc_parse_expr
extrn fsc_parse_stmt
extrn fsc_emit_epilogue
extrn fsc_v5_parse_do_switch

section '.rodata' align 8
plobj k_cfg_flip
    db 0, 6, 5, 4, 3, 2, 1
pendobj k_cfg_flip
plobj k_c_if
    db 'if', 0
pendobj k_c_if
plobj k_c_else
    db 'else', 0
pendobj k_c_else
plobj k_c_while
    db 'while', 0
pendobj k_c_while
plobj k_c_for
    db 'for', 0
pendobj k_c_for
plobj k_c_discard
    db 'discard', 0
pendobj k_c_discard
plobj k_c_break
    db 'break', 0
pendobj k_c_break
plobj k_c_cont
    db 'continue', 0
pendobj k_c_cont
plobj k_c_ret
    db 'return', 0
pendobj k_c_ret

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; void cfg_eval_cond_p0(fsc_glsl_ctx_t *c=rdi)
plfunc cfg_eval_cond_p0
    push rbx
    push r12
    sub rsp, 32                 ; [rsp]=fsc_val_t a (28B)
    mov rbx, rdi
    xor r12d, r12d              ; inv = 0
    cmp dword [rbx + CTX_TOK], FT_BANG
    jne .ex
    mov r12d, 1
    call PLT.fsc_lex_next
.ex:
    mov rdi, rsp
    mov rsi, rbx
    call PLT.fsc_parse_expr
    mov rcx, [rbx + CTX_NINSNS]
    test rcx, rcx
    jz .not_fs
    mov rax, [rbx + CTX_INSNS + rcx * 8 - 8]
    test al, al
    jnz .not_fs
    mov rdx, rax
    shr rdx, 60
    cmp rdx, 2
    jne .not_fs
    mov rdx, rax
    shr rdx, 48
    and edx, 0xF
    cmp edx, 0xE
    jne .not_fs
    ; is_fsetp == 1
    test r12d, r12d
    jz .done
    mov rdx, rax
    shr rdx, 55
    and edx, 7
    lea r8, [k_cfg_flip]
    movzx edx, byte [r8 + rdx]
    shl rdx, 55
    mov r8, 0xF87FFFFFFFFFFFFF
    and rax, r8
    or rax, rdx
    mov [rbx + CTX_INSNS + rcx * 8 - 8], rax
    jmp .done
.not_fs:
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov r12d, r12d              ; keep inv
    push rax
    sub rsp, 8
    mov rdi, rbx
    mov esi, eax
    xor edx, edx
    call se_mov32i
    add rsp, 8
    pop r9                      ; z
    mov edx, 5
    mov eax, 2
    test r12d, r12d
    cmovnz edx, eax
    mov rdi, rbx
    mov rsi, OP_FSETP
    xor ecx, ecx
    movzx r8d, byte [rsp + VAL_R]
    call se_setp
.done:
    add rsp, 32
    pop r12
    pop rbx
    pret
pendfunc cfg_eval_cond_p0

; void cfg_parse_if(fsc_glsl_ctx_t *c=rdi)
plfunc cfg_parse_if
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LPAR
    jne .e40
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov r12d, [rbx + CTX_NEXTR]
    mov rdi, rbx
    call cfg_eval_cond_p0
    mov [rbx + CTX_NEXTR], r12d
    cmp dword [rbx + CTX_TOK], FT_RPAR
    jne .e41
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov r12, [rbx + CTX_NINSNS] ; ssy_idx
    mov rdi, rbx
    mov rsi, OP_SSY
    call PLT.fsc_emit
    mov r13, [rbx + CTX_NINSNS] ; br_false
    mov rdi, rbx
    mov rsi, OP_BRA_NP0
    call PLT.fsc_emit
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .no_else
    lea rdi, [rbx + CTX_ID]
    lea rsi, [k_c_else]
    call PLT.strcmp
    test eax, eax
    jnz .no_else
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov r14, [rbx + CTX_NINSNS] ; br_end
    mov rdi, rbx
    mov rsi, OP_BRA
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r13
    mov rdx, [rbx + CTX_NINSNS]
    call se_patch_rel
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    mov r13, [rbx + CTX_NINSNS] ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP_S
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r14
    mov rdx, r13
    call se_patch_rel
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r12
    lea rdx, [r13 + 1]
    call se_patch_rel

include 'fermi_glsl_cfg_s2.inc'

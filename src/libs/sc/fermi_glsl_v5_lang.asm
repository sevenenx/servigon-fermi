; =============================================================================
; fermi_glsl_v5_lang.asm - GLSL 4.50 Structs, User Functions, do-while & switch
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn memcpy
extrn memset
extrn snprintf
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_lex_next
extrn fsc_parse_type
extrn fsc_find_var
extrn fsc_parse_expr
extrn fsc_parse_stmt

section '.rodata' align 8
plobj k_l_in
    db 'in', 0
pendobj k_l_in
plobj k_l_out
    db 'out', 0
pendobj k_l_out
plobj k_l_inout
    db 'inout', 0
pendobj k_l_inout
plobj k_l_do
    db 'do', 0
pendobj k_l_do
plobj k_l_while
    db 'while', 0
pendobj k_l_while
plobj k_l_switch
    db 'switch', 0
pendobj k_l_switch
plobj k_l_case
    db 'case', 0
pendobj k_l_case
plobj k_l_default
    db 'default', 0
pendobj k_l_default
plobj k_l_fmt_sf
    db '%.14s$%.14s', 0
pendobj k_l_fmt_sf

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; void lg_cpy(dst=rdi, src=rsi, lim=edx)
plfunc lg_cpy
    xor ecx, ecx
.lp:
    cmp ecx, edx
    jae .z
    mov al, [rsi + rcx]
    mov [rdi + rcx], al
    test al, al
    jz .r
    inc ecx
    jmp .lp
.z:
    mov byte [rdi + rdx], 0
.r:
    pret
pendfunc lg_cpy

; int fsc_v5_find_struct(c=rdi, name=rsi)
pfunc fsc_v5_find_struct
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    xor r13d, r13d
.lp:
    cmp r13d, [rbx + CTX_NSTRUCTS]
    jae .nf
    imul rax, r13, SZ_STRUCT
    lea rdi, [rbx + CTX_STRUCTS + rax]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jz .hit
    inc r13d
    jmp .lp
.hit:
    mov eax, r13d
    jmp .ret
.nf:
    mov eax, -1
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_find_struct

; int fsc_v5_parse_struct(c=rdi)
pfunc fsc_v5_parse_struct
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .e50
    mov eax, [rbx + CTX_NSTRUCTS]
    cmp eax, 8
    jae .e50
    imul r12, rax, SZ_STRUCT
    inc eax
    mov [rbx + CTX_NSTRUCTS], eax
    lea r12, [rbx + CTX_STRUCTS + r12] ; st
    mov rdi, r12
    xor esi, esi
    mov edx, SZ_STRUCT
    call PLT.memset
    mov rdi, r12
    lea rsi, [rbx + CTX_ID]
    mov edx, 31
    call lg_cpy
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_LBRC
    jne .e50
    mov rdi, rbx
    call PLT.fsc_lex_next
.lp:
    mov eax, [rbx + CTX_TOK]
    cmp eax, FT_RBRC
    je .after
    cmp eax, FT_EOF
    je .after
    cmp dword [rbx + CTX_ERR], 0
    jne .after
    xor eax, eax
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .no_ty
    lea rdi, [rbx + CTX_ID]
    call PLT.fsc_parse_type
.no_ty:
    test eax, eax
    jnz .got_ty
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp
.got_ty:
    mov r13d, eax               ; ty
    mov rdi, rbx
    call PLT.fsc_lex_next
    cmp dword [rbx + CTX_TOK], FT_ID
    jne .c_semi
    movzx eax, byte [r12 + STC_NFIELDS]
    cmp eax, 8
    jae .c_semi
    imul rdx, rax, 24
    lea rdi, [r12 + STC_FNAME + rdx]
    lea rsi, [rbx + CTX_ID]
    mov edx, 23
    call lg_cpy
    movzx eax, byte [r12 + STC_NFIELDS]
    mov [r12 + STC_FTYPE + rax], r13b
    inc al
    mov [r12 + STC_NFIELDS], al
    mov rdi, rbx
    call PLT.fsc_lex_next
.c_semi:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .lp
    mov rdi, rbx
    call PLT.fsc_lex_next
    jmp .lp

include 'fermi_glsl_v5_lang_s2.inc'

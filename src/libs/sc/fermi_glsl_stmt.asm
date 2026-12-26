; =============================================================================
; fermi_glsl_stmt.asm - GLSL Statements, Prologue/Epilogue & fsc_compile_glsl
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn strlen
extrn strstr
extrn memcpy
extrn memset
extrn snprintf
extrn calloc
extrn free
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_lex_next
extrn fsc_parse_type
extrn fsc_find_var
extrn fsc_parse_globals
extrn fsc_parse_expr
extrn fsc_parse_cfg_stmt
extrn fsc_v5_find_struct
extrn fsc_v5_decl_struct_var
extrn fsc_v5_call_fn
extrn fsc_v5_compile_compute

section '.rodata' align 8
plobj k_st_const
    db 'const', 0
pendobj k_st_const
plobj k_st_empty
    db 0
pendobj k_st_empty
plobj k_st_glpos
    db 'gl_Position', 0
pendobj k_st_glpos
plobj k_st_glfc
    db 'gl_FragColor', 0
pendobj k_st_glfc
plobj k_st_glfd
    db 'gl_FragData', 0
pendobj k_st_glfd
plobj k_st_fmt_sf
    db '%.14s$%.14s', 0
pendobj k_st_fmt_sf
plobj k_st_fmt_arr
    db '%.24s$%d', 0
pendobj k_st_fmt_arr

section '.text' executable align 16
include 'fermi_sc_emit.inc'
include 'fermi_sc_sph.inc'

; int st_swiz_c(int ch=edi)
plfunc st_swiz_c
    cmp dil, 'x'
    je .z0
    cmp dil, 'r'
    je .z0
    cmp dil, 's'
    je .z0
    cmp dil, 'y'
    je .z1
    cmp dil, 'g'
    je .z1
    cmp dil, 't'
    je .z1
    cmp dil, 'z'
    je .z2
    cmp dil, 'b'
    je .z2
    cmp dil, 'p'
    je .z2
    cmp dil, 'w'
    je .z3
    cmp dil, 'a'
    je .z3
    cmp dil, 'q'
    je .z3
    mov eax, -1
    pret
.z0: xor eax, eax
    pret
.z1: mov eax, 1
    pret
.z2: mov eax, 2
    pret
.z3: mov eax, 3
    pret
pendfunc st_swiz_c

; void st_cpy_lim(dst=rdi, src=rsi, max=edx)
plfunc st_cpy_lim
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
pendfunc st_cpy_lim

; void st_assign_regs(c=rdi, dst=rsi, dcnt=edx, mask=rcx, op=r8d, rhs=r9)
plfunc st_assign_regs
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [rsp]=dcnt, [rsp+4]=op, [rsp+8]=n, [rsp+16]=rhs, [rsp+24]=rs, [rsp+28]=rd
    mov rbx, rdi                ; c
    mov r12, rsi                ; dst
    mov [rsp], edx              ; dcnt
    mov r13, rcx                ; mask
    mov [rsp + 4], r8d          ; op
    mov [rsp + 16], r9          ; rhs
    cmp byte [r13], 0
    je .use_dcnt
    mov rdi, r13
    call PLT.strlen
    mov [rsp + 8], eax
    jmp .lp_init
.use_dcnt:
    mov eax, [rsp]
    mov [rsp + 8], eax
.lp_init:
    xor r15d, r15d
.lp:
    cmp r15d, [rsp + 8]
    jge .done
    cmp byte [r13], 0
    je .di_i
    movzx edi, byte [r13 + r15]
    call st_swiz_c
    jmp .di_chk
.di_i:
    mov eax, r15d
.di_chk:
    test eax, eax
    js .nx
    cmp eax, [rsp]
    jge .nx
    movzx r14d, byte [r12 + rax] ; rd
    mov rcx, [rsp + 16]         ; rhs
    movzx edx, byte [rcx + VAL_TYPE]
    xor eax, eax
    cmp edx, 1
    je .rs_ld
    cmp r15d, edx
    cmovl eax, r15d
.rs_ld:
    movzx ecx, byte [rcx + VAL_R + rax] ; rs
    mov [rsp + 24], ecx
    mov eax, [rsp + 4]          ; op
    cmp eax, FT_EQ
    jne .o_add
    mov rdi, rbx
    mov rsi, OP_MOV
    mov edx, r14d
    call se_ds26
    jmp .nx
.o_add:
    cmp eax, FT_ADDEQ
    jne .o_sub
    mov rsi, OP_FADD
    jmp .o_3
.o_sub:
    cmp eax, FT_SUBEQ
    jne .o_mul
    mov rsi, OP_FSUB
    jmp .o_3

include 'fermi_glsl_stmt_s2.inc'

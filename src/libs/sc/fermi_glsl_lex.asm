; =============================================================================
; fermi_glsl_lex.asm - GLSL 1.00..4.50 Lexer, Types, Register Alloc & Globals
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'

extrn strcmp
extrn strtof
extrn memcpy
extrn memset
extrn fsc_v5_parse_struct
extrn fsc_v5_parse_fn_def

section '.rodata' align 8
plobj k_type_tbl
    db 'float', 0, FSC_TY_FLOAT
    db 'int', 0, FSC_TY_FLOAT
    db 'uint', 0, FSC_TY_FLOAT
    db 'bool', 0, FSC_TY_FLOAT
    db 'vec2', 0, FSC_TY_VEC2
    db 'ivec2', 0, FSC_TY_VEC2
    db 'uvec2', 0, FSC_TY_VEC2
    db 'vec3', 0, FSC_TY_VEC3
    db 'ivec3', 0, FSC_TY_VEC3
    db 'uvec3', 0, FSC_TY_VEC3
    db 'vec4', 0, FSC_TY_VEC4
    db 'ivec4', 0, FSC_TY_VEC4
    db 'uvec4', 0, FSC_TY_VEC4
    db 'mat2', 0, FSC_TY_MAT2
    db 'mat3', 0, FSC_TY_MAT3
    db 'mat4', 0, FSC_TY_MAT4
    db 'sampler2D', 0, FSC_TY_SAMP2D
    db 'sampler2DArray', 0, FSC_TY_SAMP2D
    db 'sampler3D', 0, FSC_TY_SAMP2D
    db 'samplerCube', 0, FSC_TY_SAMPCUBE
    db 'sampler2DShadow', 0, FSC_TY_SAMPSHADOW
    db 0
pendobj k_type_tbl

plobj k_single_toks
    db '(', FT_LPAR, ')', FT_RPAR, '{', FT_LBRC, '}', FT_RBRC
    db '[', FT_LBRK, ']', FT_RBRK, ';', FT_SEMI, ',', FT_COMMA
    db '.', FT_DOT, '?', FT_QMARK, ':', FT_COLON, '%', FT_MOD
    db '^', FT_BXOR, 0
pendobj k_single_toks

plobj k_qual_tbl
    db 'highp', 0, 1, 'mediump', 0, 1, 'lowp', 0, 1
    db 'const', 0, 1, 'flat', 0, 1, 0
pendobj k_qual_tbl

plobj k_s_location
    db 'location', 0
pendobj k_s_location
plobj k_s_binding
    db 'binding', 0
pendobj k_s_binding
plobj k_s_layout
    db 'layout', 0
pendobj k_s_layout
plobj k_s_struct
    db 'struct', 0
pendobj k_s_struct
plobj k_s_precision
    db 'precision', 0
pendobj k_s_precision
plobj k_s_void
    db 'void', 0
pendobj k_s_void
plobj k_s_main
    db 'main', 0
pendobj k_s_main
plobj k_s_attribute
    db 'attribute', 0
pendobj k_s_attribute
plobj k_s_in
    db 'in', 0
pendobj k_s_in
plobj k_s_uniform
    db 'uniform', 0
pendobj k_s_uniform
plobj k_s_varying
    db 'varying', 0
pendobj k_s_varying
plobj k_s_out
    db 'out', 0
pendobj k_s_out

section '.text' executable align 16

; const fsc_var_t *fsc_find_unif(const fsc_prog_t *p, const char *name)
pfunc fsc_find_unif
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13d, [rbx + PR_NUNIFS]
    xor r14d, r14d
.lp:
    cmp r14d, r13d
    jae .nf
    imul rax, r14, SZ_VAR
    lea rdi, [rbx + PR_UNIFS + rax]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jnz .nx
    imul rax, r14, SZ_VAR
    lea rax, [rbx + PR_UNIFS + rax]
    jmp .ret
.nx:
    inc r14d
    jmp .lp
.nf:
    xor eax, eax
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_find_unif

; const fsc_var_t *fsc_find_attr(const fsc_prog_t *p, const char *name)
pfunc fsc_find_attr
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13d, [rbx + PR_NATTRS]
    xor r14d, r14d
.lp:
    cmp r14d, r13d
    jae .nf
    imul rax, r14, SZ_VAR
    lea rdi, [rbx + PR_ATTRS + rax]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jnz .nx
    imul rax, r14, SZ_VAR
    lea rax, [rbx + PR_ATTRS + rax]
    jmp .ret
.nx:
    inc r14d
    jmp .lp
.nf:
    xor eax, eax
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_find_attr

; void fsc_emit(fsc_glsl_ctx_t *c, uint64_t ins)
pfunc fsc_emit
    mov rax, [rdi + CTX_NINSNS]
    cmp rax, FSC_MAX_INSNS
    jae .ovf
    mov [rdi + CTX_INSNS + rax * 8], rsi
    inc rax
    mov [rdi + CTX_NINSNS], rax
    pret
.ovf:
    mov dword [rdi + CTX_ERR], -1
    pret
pendfunc fsc_emit

include 'fermi_glsl_lex_p2.inc'
include 'fermi_glsl_lex_p3.inc'
pic_noexec_stack

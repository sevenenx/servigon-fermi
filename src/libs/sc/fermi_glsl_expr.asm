; =============================================================================
; fermi_glsl_expr.asm - Recursive-Descent GLSL 4.50 Expressions & Operators
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn strlen
extrn memcpy
extrn memset
extrn snprintf
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_lex_next
extrn fsc_parse_type
extrn fsc_find_var
extrn fsc_emit_builtin
extrn fsc_v5_call_fn

section '.rodata' align 8
plobj k_e_true
    db 'true', 0
pendobj k_e_true
plobj k_e_false
    db 'false', 0
pendobj k_e_false
plobj k_e_fragc
    db 'gl_FragCoord', 0
pendobj k_e_fragc
plobj k_e_instid
    db 'gl_InstanceID', 0
pendobj k_e_instid
plobj k_e_vtxid
    db 'gl_VertexID', 0
pendobj k_e_vtxid
plobj k_e_gid
    db 'gl_GlobalInvocationID', 0
pendobj k_e_gid
plobj k_e_lid
    db 'gl_LocalInvocationID', 0
pendobj k_e_lid
plobj k_e_wgid
    db 'gl_WorkGroupID', 0
pendobj k_e_wgid
plobj k_fmt_sf
    db '%.14s$%.14s', 0
pendobj k_fmt_sf
plobj k_fmt_arr
    db '%.24s$%d', 0
pendobj k_fmt_arr

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; int ex_swiz_idx(int ch=edi)
plfunc ex_swiz_idx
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
pendfunc ex_swiz_idx

; void ex_make_const(fsc_val_t *out=rdi, fsc_glsl_ctx_t *c=rsi, uint32_t fbits=edx)
plfunc ex_make_const
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    mov r13d, edx
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    mov byte [rbx + VAL_TYPE], 1
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R], al
    mov rdi, r12
    mov esi, eax
    mov edx, r13d
    call se_mov32i
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc ex_make_const

; void ex_load_ssbo_elem(out=rdi, c=rsi, v=rdx, idx=rcx)
plfunc ex_load_ssbo_elem
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=ii, [rsp+4]=lo, [rsp+8]=hi, [rsp+12]=sh
    mov rbx, rdi                ; out
    mov r12, rsi                ; c
    mov r13, rdx                ; v
    mov r14, rcx                ; idx
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    movzx eax, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], al
    mov ecx, 4
    cmp eax, 4
    je .sh_ok
    mov ecx, 3
    cmp eax, 2
    je .sh_ok
    mov ecx, 2

include 'fermi_glsl_expr_s2.inc'

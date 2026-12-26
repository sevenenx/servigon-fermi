; =============================================================================
; fermi_glsl_v5_stages.asm - GLSL Compute, Geometry & Tessellation -> sm_21 SASS
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn memcpy
extrn memset
extrn calloc
extrn free
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_lex_next
extrn fsc_parse_type
extrn fsc_find_var
extrn fsc_parse_expr
extrn fsc_parse_stmt
extrn fsc_v5_parse_struct
extrn fsc_v5_parse_fn_def

section '.rodata' align 8
plobj k_5_layout
    db 'layout', 0
pendobj k_5_layout
plobj k_5_lsx
    db 'local_size_x', 0
pendobj k_5_lsx
plobj k_5_lsy
    db 'local_size_y', 0
pendobj k_5_lsy
plobj k_5_lsz
    db 'local_size_z', 0
pendobj k_5_lsz
plobj k_5_bind
    db 'binding', 0
pendobj k_5_bind
plobj k_5_maxv
    db 'max_vertices', 0
pendobj k_5_maxv
plobj k_5_verts
    db 'vertices', 0
pendobj k_5_verts
plobj k_5_struct
    db 'struct', 0
pendobj k_5_struct
plobj k_5_buffer
    db 'buffer', 0
pendobj k_5_buffer
plobj k_5_shared
    db 'shared', 0
pendobj k_5_shared
plobj k_5_unif
    db 'uniform', 0
pendobj k_5_unif
plobj k_5_void
    db 'void', 0
pendobj k_5_void
plobj k_5_main
    db 'main', 0
pendobj k_5_main
plobj k_5_bar
    db 'barrier', 0
pendobj k_5_bar

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; void st5_cpy31(dst=rdi, src=rsi)
plfunc st5_cpy31
    xor ecx, ecx
.lp:
    cmp ecx, 31
    jae .z
    mov al, [rsi + rcx]
    mov [rdi + rcx], al
    test al, al
    jz .r
    inc ecx
    jmp .lp
.z:
    mov byte [rdi + 31], 0
.r:
    pret
pendfunc st5_cpy31

; void st5_emit_ssbo_addr(c=rdi, bind=esi, idx_f=edx, stride_shl=ecx)
plfunc st5_emit_ssbo_addr
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=ii, [rsp+4]=lo, [rsp+8]=hi
    mov rbx, rdi                ; c
    mov r12d, esi               ; bind
    mov r13d, edx               ; idx_f
    mov r14d, ecx               ; stride_shl
    call PLT.fsc_alloc_r
    mov [rsp], eax              ; ii
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 4], eax          ; lo
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 8], eax          ; hi
    mov rdi, rbx
    mov rsi, OP_F2I_S32
    mov edx, [rsp]
    mov ecx, r13d
    call se_ds26
    mov rdi, rbx
    mov rsi, OP_SHL
    mov edx, [rsp + 4]
    mov ecx, [rsp]
    mov r8d, r14d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_SHR
    mov edx, [rsp + 8]
    mov ecx, [rsp]
    mov r8d, 32
    sub r8d, r14d
    call se_dab
    mov rdi, rbx
    mov rsi, OP_LDC64
    mov edx, 4
    xor ecx, ecx
    mov r8d, r12d
    shl r8d, 3
    call se_ldc
    mov rdi, rbx
    mov rsi, OP_IADD_CC
    mov edx, 4
    mov ecx, 4
    mov r8d, [rsp + 4]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_IADD_X
    mov edx, 5
    mov ecx, 5
    mov r8d, [rsp + 8]
    call se_dab
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc st5_emit_ssbo_addr

include 'fermi_glsl_v5_stages_p2.inc'
include 'fermi_glsl_v5_stages_p3.inc'
pic_noexec_stack

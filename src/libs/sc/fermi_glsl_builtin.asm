; =============================================================================
; fermi_glsl_builtin.asm - GLSL v4 Math, Derivatives & 2D/Cube/Shadow TEX
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn memset
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_alloc_r_aligned
extrn fsc_emit_v5_builtin

section '.rodata' align 8
plobj k_b_abs
    db 'abs', 0
pendobj k_b_abs
plobj k_b_sqrt
    db 'sqrt', 0
pendobj k_b_sqrt
plobj k_b_sin
    db 'sin', 0
pendobj k_b_sin
plobj k_b_cos
    db 'cos', 0
pendobj k_b_cos
plobj k_b_exp2
    db 'exp2', 0
pendobj k_b_exp2
plobj k_b_log2
    db 'log2', 0
pendobj k_b_log2
plobj k_b_floor
    db 'floor', 0
pendobj k_b_floor
plobj k_b_fract
    db 'fract', 0
pendobj k_b_fract
plobj k_b_dfdx
    db 'dFdx', 0
pendobj k_b_dfdx
plobj k_b_dfdy
    db 'dFdy', 0
pendobj k_b_dfdy
plobj k_b_dot
    db 'dot', 0
pendobj k_b_dot
plobj k_b_length
    db 'length', 0
pendobj k_b_length
plobj k_b_norm
    db 'normalize', 0
pendobj k_b_norm
plobj k_b_cross
    db 'cross', 0
pendobj k_b_cross
plobj k_b_reflect
    db 'reflect', 0
pendobj k_b_reflect
plobj k_b_tex2d
    db 'texture2D', 0
pendobj k_b_tex2d
plobj k_b_tex
    db 'texture', 0
pendobj k_b_tex
plobj k_b_texcube
    db 'textureCube', 0
pendobj k_b_texcube
plobj k_b_sh2d
    db 'shadow2D', 0
pendobj k_b_sh2d
plobj k_b_texlod
    db 'textureLod', 0
pendobj k_b_texlod
plobj k_b_pow
    db 'pow', 0
pendobj k_b_pow
plobj k_b_min
    db 'min', 0
pendobj k_b_min
plobj k_b_max
    db 'max', 0
pendobj k_b_max
plobj k_b_clamp
    db 'clamp', 0
pendobj k_b_clamp
plobj k_b_mix
    db 'mix', 0
pendobj k_b_mix
plobj k_b_step
    db 'step', 0
pendobj k_b_step
plobj k_b_sstep
    db 'smoothstep', 0
pendobj k_b_sstep

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; uint32_t bi_comp(const fsc_val_t *v=rdi, int i=esi)
plfunc bi_comp
    cmp byte [rdi + VAL_TYPE], 1
    jne .idx
    xor esi, esi
.idx:
    movzx eax, byte [rdi + VAL_R + rsi]
    pret
pendfunc bi_comp

; uint32_t bi_dot(c=rdi, a=rsi, b=rdx)
plfunc bi_dot
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    call PLT.fsc_alloc_r
    mov r14d, eax               ; d
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, r14d
    movzx ecx, byte [r12 + VAL_R]
    movzx r8d, byte [r13 + VAL_R]
    call se_dab
    mov r15d, 1
.lp:
    movzx eax, byte [r12 + VAL_TYPE]
    cmp r15d, eax
    jge .done
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, r14d
    movzx ecx, byte [r12 + VAL_R + r15]
    movzx r8d, byte [r13 + VAL_R + r15]
    mov r9d, r14d
    call se_dabc
    inc r15d
    jmp .lp
.done:
    mov eax, r14d
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc bi_dot

include 'fermi_glsl_builtin_p2.inc'
include 'fermi_glsl_builtin_p3.inc'
include 'fermi_glsl_builtin_p4.inc'
pic_noexec_stack

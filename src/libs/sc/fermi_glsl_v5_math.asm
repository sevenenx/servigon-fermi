; =============================================================================
; fermi_glsl_v5_math.asm - GLSL 4.50 Extended Math, Matrix & TexelFetch
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn strcmp
extrn memcpy
extrn fsc_emit
extrn fsc_alloc_r
extrn fsc_alloc_r_aligned

section '.rodata' align 8
plobj k_m_exp
    db 'exp', 0
pendobj k_m_exp
plobj k_m_log
    db 'log', 0
pendobj k_m_log
plobj k_m_tan
    db 'tan', 0
pendobj k_m_tan
plobj k_m_atan
    db 'atan', 0
pendobj k_m_atan
plobj k_m_isqrt
    db 'inversesqrt', 0
pendobj k_m_isqrt
plobj k_m_ceil
    db 'ceil', 0
pendobj k_m_ceil
plobj k_m_sign
    db 'sign', 0
pendobj k_m_sign
plobj k_m_rad
    db 'radians', 0
pendobj k_m_rad
plobj k_m_deg
    db 'degrees', 0
pendobj k_m_deg
plobj k_m_mod
    db 'mod', 0
pendobj k_m_mod
plobj k_m_dist
    db 'distance', 0
pendobj k_m_dist
plobj k_m_refr
    db 'refract', 0
pendobj k_m_refr
plobj k_m_tfetch
    db 'texelFetch', 0
pendobj k_m_tfetch
plobj k_m_tgrad
    db 'textureGrad', 0
pendobj k_m_tgrad
plobj k_m_trans
    db 'transpose', 0
pendobj k_m_trans
plobj k_m_inv
    db 'inverse', 0
pendobj k_m_inv

section '.text' executable align 16
include 'fermi_sc_emit.inc'

; uint32_t v5m_c(const fsc_val_t *v=rdi, int i=esi)
plfunc v5m_c
    cmp byte [rdi + VAL_TYPE], 1
    jne .idx
    xor esi, esi
.idx:
    movzx eax, byte [rdi + VAL_R + rsi]
    pret
pendfunc v5m_c

; uint32_t v5m_atan1(c=rdi, x=esi)
plfunc v5m_atan1
    push rbx
    push r12
    sub rsp, 64                 ; [rsp+0..55] = 14 allocated regs
    mov rbx, rdi
    mov r12d, esi
    ; Allocate ax(0), one(4), rx(8), z(12), z2(16), p(20), c1(24), c2(28), hp(32), r(36)
    xor ecx, ecx
.al1:
    cmp ecx, 10
    jge .em1
    push rcx
    sub rsp, 8
    mov rdi, rbx
    call PLT.fsc_alloc_r
    add rsp, 8
    pop rcx
    mov [rsp + rcx * 4], eax
    inc ecx
    jmp .al1
.em1:
    mov rdi, rbx
    mov rsi, OP_FABS
    mov edx, [rsp]
    mov ecx, r12d
    xor r8d, r8d
    call se_dab
    mov rdi, rbx
    mov esi, [rsp + 4]
    mov edx, F32_ONE
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_MUFU
    mov edx, [rsp + 8]
    mov ecx, [rsp]
    mov r8d, 4
    call se_dab
    mov rdi, rbx
    mov rsi, OP_FSETP
    mov edx, 4
    xor ecx, ecx
    mov r8d, [rsp]
    mov r9d, [rsp + 4]
    call se_setp
    mov rdi, rbx
    mov rsi, OP_SELP
    mov edx, [rsp + 12]
    mov ecx, [rsp + 8]
    mov r8d, [rsp]
    xor r9d, r9d
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 16]
    mov ecx, [rsp + 12]
    mov r8d, ecx
    call se_dab
    mov rdi, rbx
    mov esi, [rsp + 24]
    mov edx, F32_ATAN_C1
    call se_mov32i
    mov rdi, rbx
    mov esi, [rsp + 28]
    mov edx, F32_ATAN_C2
    call se_mov32i
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 20]
    mov ecx, [rsp + 28]
    mov r8d, [rsp + 16]
    mov r9d, [rsp + 24]
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FFMA
    mov edx, [rsp + 20]
    mov ecx, [rsp + 20]
    mov r8d, [rsp + 16]
    mov r9d, [rsp + 4]
    call se_dabc
    mov rdi, rbx
    mov rsi, OP_FMUL
    mov edx, [rsp + 20]
    mov ecx, [rsp + 20]
    mov r8d, [rsp + 12]
    call se_dab
    mov rdi, rbx
    mov esi, [rsp + 32]
    mov edx, F32_HALF_PI
    call se_mov32i
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rsp + 40], eax         ; fold
    mov rdi, rbx
    mov rsi, OP_FSUB
    mov edx, eax
    mov ecx, [rsp + 32]
    mov r8d, [rsp + 20]
    call se_dab
    mov rdi, rbx
    mov rsi, OP_SELP
    mov edx, [rsp + 36]
    mov ecx, [rsp + 40]
    mov r8d, [rsp + 20]
    xor r9d, r9d
    call se_dabc

include 'fermi_glsl_v5_math_s2.inc'

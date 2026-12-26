; =============================================================================
; libgl_imm.asm - 100% Pure FASM2 Immediate Mode & VRAM Display Lists
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn malloc
extrn realloc
extrn free
extrn memset
extrn memcpy
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fglx_cur
extrn fglx_cm_mul

section '.text' executable align 16

; static void _push_v(fglx_ctx_t *c, const fglx_vtx_t *v)
plfunc _push_v
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    mov eax, [rbx + CTX_REC_N]
    cmp eax, [rbx + CTX_REC_CAP]
    jb .store
    mov ecx, [rbx + CTX_REC_CAP]
    test ecx, ecx
    jz .init_cap
    shl ecx, 1
    jmp .do_re
.init_cap:
    mov ecx, 1024
.do_re:
    mov [rbx + CTX_REC_CAP], ecx
    mov rdi, [rbx + CTX_REC_V]
    mov esi, ecx
    shl rsi, 6
    call PLT.realloc
    mov [rbx + CTX_REC_V], rax
.store:
    mov rdx, [rbx + CTX_REC_V]
    test rdx, rdx
    jz .r
    mov eax, [rbx + CTX_REC_N]
    mov ecx, eax
    inc ecx
    mov [rbx + CTX_REC_N], ecx
    shl rax, 6
    add rdx, rax
    movups xmm0, [r12]
    movups xmm1, [r12 + 16]
    movups xmm2, [r12 + 32]
    movups xmm3, [r12 + 48]
    movups [rdx], xmm0
    movups [rdx + 16], xmm1
    movups [rdx + 32], xmm2
    movups [rdx + 48], xmm3
.r: pop r12
    pop rbx
    pret
pendfunc _push_v

; static void _transpose4(uint32_t dst[16], const float src[16])
plfunc _transpose4
    movups xmm0, [rsi]
    movups xmm1, [rsi + 16]
    movups xmm2, [rsi + 32]
    movups xmm3, [rsi + 48]
    movaps xmm4, xmm0
    unpcklps xmm4, xmm1
    movaps xmm5, xmm2
    unpcklps xmm5, xmm3
    movaps xmm6, xmm0
    unpckhps xmm6, xmm1
    movaps xmm7, xmm2
    unpckhps xmm7, xmm3
    movaps xmm0, xmm4
    movlhps xmm0, xmm5
    movaps xmm1, xmm5
    movhlps xmm1, xmm4
    movaps xmm2, xmm6
    movlhps xmm2, xmm7
    movaps xmm3, xmm7
    movhlps xmm3, xmm6
    movups [rdi], xmm0
    movups [rdi + 16], xmm1
    movups [rdi + 32], xmm2
    movups [rdi + 48], xmm3
    pret
pendfunc _transpose4

include 'libgl_imm_p1b.inc'
include 'libgl_imm_p2.inc'
include 'libgl_imm_p3.inc'
pic_noexec_stack

; =============================================================================
; libfermi_prime.asm - 100% Pure FASM2 Zero-Compute-Switch M2MF GTT + SSSE3 pshufb
; Hand-unrolled 16-pixel (64B cache-line) SSSE3 RGBA->XRGB swizzle (0 AVX2!)
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn malloc
extrn free
extrn snprintf
extrn fermi_bridge_stat
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn fermi_load_kernel_file
extrn fermi_alloc
extrn fermi_free
extrn fermi_dma_copy
extrn fermi_launch
extrn fermi_read
extrn fermi_sync
extrn fermi_flush_tx
extrn fermi_adv_detile_rt

section '.bss' writeable align 16
plobj g_lut565
    rd 65536
pendobj g_lut565
plobj g_lut_ready
    rd 1
pendobj g_lut_ready

section '.rodata' align 16
plobj k_shuf_rgba_xrgb
    db 2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15
pendobj k_shuf_rgba_xrgb
plobj k_alpha_ff
    dd 0xFF000000, 0xFF000000, 0xFF000000, 0xFF000000
pendobj k_alpha_ff
plobj k_def_sdir
    db FERMI_DEFAULT_DIST_DIR, 0
pendobj k_def_sdir
plobj k_fmt_1x1
    db '%s/pack_rgb565_1x1_sm21.bin', 0
pendobj k_fmt_1x1
plobj k_fmt_2x2
    db '%s/pack_rgb565_2x2_sm21.bin', 0
pendobj k_fmt_2x2

section '.text' executable align 16

plfunc init_lut565
    cmp dword [g_lut_ready], 0
    jne .r
    lea rdi, [g_lut565]
    xor ecx, ecx
.l: mov eax, ecx
    shr eax, 11
    imul eax, eax, 255
    xor edx, edx
    mov r8d, 31
    div r8d
    shl eax, 16
    or eax, 0xFF000000
    mov r9d, eax
    mov eax, ecx
    shr eax, 5
    and eax, 63
    imul eax, eax, 255
    xor edx, edx
    mov r8d, 63
    div r8d
    shl eax, 8
    or r9d, eax
    mov eax, ecx
    and eax, 31
    imul eax, eax, 255
    xor edx, edx
    mov r8d, 31
    div r8d
    or r9d, eax
    mov [rdi + rcx*4], r9d
    inc ecx
    cmp ecx, 65536
    jb .l
    mov dword [g_lut_ready], 1
.r: pret
pendfunc init_lut565

; Hand-unrolled 16 px/iter (64B cache-line) SSSE3 pshufb RGBA8 -> XRGB8888
; void swiz_rgba_xrgb_row(uint32_t *dst, const uint32_t *src, size_t n)
plfunc swiz_rgba_xrgb_row
    movdqa xmm6, [k_shuf_rgba_xrgb]
    movdqa xmm7, [k_alpha_ff]
    mov rcx, rdx
    shr rcx, 4                  ; n / 16
    jz .t4
.l16:
    movdqu xmm0, [rsi]
    movdqu xmm1, [rsi + 16]
    movdqu xmm2, [rsi + 32]
    movdqu xmm3, [rsi + 48]
    pshufb xmm0, xmm6
    pshufb xmm1, xmm6
    pshufb xmm2, xmm6
    pshufb xmm3, xmm6
    por xmm0, xmm7
    por xmm1, xmm7
    por xmm2, xmm7
    por xmm3, xmm7
    movdqu [rdi], xmm0
    movdqu [rdi + 16], xmm1
    movdqu [rdi + 32], xmm2
    movdqu [rdi + 48], xmm3
    add rsi, 64
    add rdi, 64
    dec rcx
    jnz .l16
.t4:
    mov rcx, rdx
    and rcx, 15
    shr rcx, 2                  ; remaining 4-px chunks
    jz .t1
.l4:
    movdqu xmm0, [rsi]
    pshufb xmm0, xmm6
    por xmm0, xmm7
    movdqu [rdi], xmm0
    add rsi, 16
    add rdi, 16
    dec rcx
    jnz .l4
.t1:
    and edx, 3
    jz .done
.l1:
    mov eax, [rsi]
    bswap eax
    shr eax, 8
    or eax, 0xFF000000
    mov [rdi], eax
    add rsi, 4
    add rdi, 4
    dec edx
    jnz .l1
.done:
    pret
pendfunc swiz_rgba_xrgb_row

plfunc copy_swiz_rows
    push rbx
    push r12
    push r13
    push r14
    push r15
    cmp edx, ecx
    jne .rows
    mov eax, ecx
    imul rax, r8
    mov rdx, rax
    call swiz_rgba_xrgb_row
    jmp .ret
.rows:
    mov rbx, rdi                ; dst
    mov r12, rsi                ; src
    mov r13d, edx               ; rt_w
    shl r13, 2
    mov r14d, ecx               ; w
    mov r15d, r8d               ; h
.rl:
    test r15d, r15d
    jz .ret
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r14
    call swiz_rgba_xrgb_row
    lea rbx, [rbx + r14*4]
    add r12, r13
    dec r15d
    jmp .rl

include 'libfermi_prime_s2.inc'

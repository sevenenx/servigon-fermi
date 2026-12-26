; =============================================================================
; libgles2_draw.asm - Pure FASM2 Custom Draw Packing & Primitive Expansion
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gles2_defs.inc'

extrn calloc
extrn malloc
extrn free
extrn memcpy
extrn strcmp
extrn fgl_flush_frame
extrn fermi_alloc
extrn fermi_write

section '.text' executable align 16

; static uint32_t _idx_at(const uint8_t *base, uint32_t type, int i)
plfunc _idx_at
    movsxd rdx, edx
    cmp esi, GL_UNSIGNED_SHORT
    jne .chk_b
    movzx eax, word [rdi + rdx*2]
    pret
.chk_b:
    cmp esi, GL_UNSIGNED_BYTE
    jne .u32
    movzx eax, byte [rdi + rdx]
    pret
.u32:
    mov eax, [rdi + rdx*4]
    pret
pendfunc _idx_at

; static int _src_idx_for_slot(const fgl_prog_t *pr, uint32_t slot)
plfunc _src_idx_for_slot
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; pr
    mov r12d, esi               ; slot
    test rbx, rbx
    jz .fallback
    mov rax, [rbx + PROG_VP]
    test rax, rax
    jz .fallback
    cmp r12d, [rax + FSC_N_ATTRS]
    jae .fallback
    imul rcx, r12, SZ_FSC_VAR
    lea r13, [rax + FSC_ATTRS + rcx + FSCV_NAME]
    xor r14d, r14d
.loop:
    mov rax, r14
    shl rax, 5
    lea rdi, [rbx + PROG_ATTR_BIND + rax]
    cmp byte [rdi], 0
    je .next
    mov rsi, r13
    call PLT.strcmp
    test eax, eax
    jnz .next
    mov eax, r14d
    jmp .done
.next:
    inc r14d
    cmp r14d, 8
    jb .loop
.fallback:
    mov eax, r12d
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _src_idx_for_slot

; Helper: fetch vertex index i given params struct in rbx:
; [rbx+0]=mode, [rbx+4]=indexed, [rbx+8]=first, [rbx+12]=count,
; [rbx+16]=idx_type, [rbx+24]=ib_ptr
plfunc _get_vtx
    cmp dword [rbx + 4], 0
    jz .non_idx
    mov rdi, [rbx + 24]
    mov esi, [rbx + 16]
    mov edx, ecx
    call _idx_at
    pret
.non_idx:
    mov eax, [rbx + 8]
    add eax, ecx
    pret
pendfunc _get_vtx

include 'libgles2_draw_exp.inc'
include 'libgles2_draw_p2.inc'
include 'libgles2_draw_p2b.inc'
pic_noexec_stack

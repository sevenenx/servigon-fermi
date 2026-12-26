; =============================================================================
; libgl_core45.asm - 100% Pure FASM2 OpenGL 4.3-4.5 Compute/GTT/Query/Sync/RGTC
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn malloc
extrn free
extrn memset
extrn memcpy
extrn fermi_free
extrn fermi_write
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn fermi_launch
extrn fermi_sync
extrn fermi_dma_copy
extrn fermi_3d_upload_tex
extrn fglx_cur
extrn fglx_flush_frame
extrn fgl_core_get
extrn fgl_core_flush
extrn glBufferData
extrn glBindBufferBase
extrn glDrawArraysInstanced
extrn glDrawElementsInstanced
extrn glTexImage2D

section '.rodata' align 8
plobj k_f_zero
    dd 0x00000000               ; 0.0f
pendobj k_f_zero
plobj k_f_one
    dd 0x3F800000               ; 1.0f
pendobj k_f_one
plobj k_f_255
    dd 0x437F0000               ; 255.0f
pendobj k_f_255
plobj k_f_half
    dd 0x3F000000               ; 0.5f
pendobj k_f_half

section '.text' executable align 16

plfunc _c45_tgt_buf
    cmp esi, GL_ELEMENT_ARRAY_BUFFER
    je .ebo
    cmp esi, GL_UNIFORM_BUFFER
    je .ubo
    cmp esi, GL_SHADER_STORAGE_BUFFER
    je .ssbo
    cmp esi, GL_DRAW_INDIRECT_BUFFER
    je .ind
    cmp esi, GL_DISPATCH_INDIRECT_BUF
    je .ind
    mov eax, [rdi + CR_BVBO]
    pret
.ebo: mov eax, [rdi + CR_BEBO]
    pret
.ubo: mov eax, [rdi + CR_BUBO]
    pret
.ssbo: mov eax, [rdi + CR_BSSBO]
    pret
.ind: mov eax, [rdi + CR_BINDIR]
    pret
pendfunc _c45_tgt_buf

pfunc glBufferStorage
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=tgt, [4]=flags, [8]=sz, [16]=data
    mov [rsp + 0], edi
    mov [rsp + 8], rsi
    mov [rsp + 16], rdx
    mov [rsp + 4], ecx
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    mov r12, [rsp + 8]          ; sz
    test r12, r12
    jle .done
    mov rdi, rax
    mov esi, [rsp + 0]
    call _c45_tgt_buf
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_BUFS
    jae .done
    mov r13, [rbx + CTX_CORE]
    imul rax, rax, SZ_BUF
    lea r14, [r13 + CR_BUFS + rax] ; b
    cmp dword [r14 + BUF_IS_GTT], 0
    je .chk_v
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r14 + BUF_GTT]
    call PLT.fermi_gtt_free
    mov dword [r14 + BUF_IS_GTT], 0
    mov qword [r14 + BUF_CPU], 0
    mov qword [r14 + BUF_VA], 0
    jmp .alloc
.chk_v:
    mov rsi, [r14 + BUF_VA]
    test rsi, rsi
    jz .alloc
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
    mov rdi, [r14 + BUF_CPU]
    call PLT.free
    mov qword [r14 + BUF_CPU], 0
    mov qword [r14 + BUF_VA], 0
.alloc:
    test dword [rsp + 4], (GL_MAP_PERSISTENT_BIT or GL_MAP_COHERENT_BIT)
    jz .fb
    lea rsi, [r12 + 4095]
    and rsi, -4096
    mov rdi, [rbx + CTX_GPU]
    lea rdx, [r14 + BUF_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .fb
    mov dword [r14 + BUF_IS_GTT], 1
    mov rax, [r14 + BUF_GTT + GTT_VA]
    mov [r14 + BUF_VA], rax
    mov rax, [r14 + BUF_GTT + GTT_CPU]
    mov [r14 + BUF_CPU], rax
    mov [r14 + BUF_SIZE], r12
    mov rsi, [rsp + 16]
    test rsi, rsi
    jz .done
    mov rdi, rax
    mov rdx, r12
    call PLT.memcpy
    jmp .done
.fb:
    mov edi, [rsp + 0]
    mov rsi, r12
    mov rdx, [rsp + 16]
    mov ecx, GL_DYNAMIC_DRAW
    call PLT.glBufferData
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBufferStorage

include 'libgl_core45_p2.inc'
include 'libgl_core45_p3.inc'
include 'libgl_core45_p4.inc'
pic_noexec_stack

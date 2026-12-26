; =============================================================================
; libgl_core33.asm - 100% Pure FASM2 OpenGL 3.3/4.2 Core VAO/VBO/Draw/Flush
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn calloc
extrn free
extrn memset
extrn memcpy
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_gtt_free
extrn fermi_adv_render
extrn fermi_adv_detile_rt
extrn fglx_cur
extrn fgl_tex_ensure_tic

section '.text' executable align 16

pfunc fgl_core_get
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .null
    mov rax, [rdi + CTX_CORE]
    test rax, rax
    jnz .ret
    mov rbx, rdi
    mov edi, 1
    mov esi, SZ_FGL_CORE
    call PLT.calloc
    mov [rbx + CTX_CORE], rax
    test rax, rax
    jz .ret
    mov dword [rax + CR_DFNC], 0x201
    mov dword [rax + CR_SFNC], 0x207
    mov dword [rax + CR_SMSK], 0xFF
    mov dword [rax + CR_SWMK], 0xFF
    mov dword [rax + CR_SFL], 0x1E00
    mov dword [rax + CR_SZF], 0x1E00
    mov dword [rax + CR_SZP], 0x1E00
    jmp .ret
.null:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc fgl_core_get

pfunc fgl_core_destroy
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov r12, [rdi + CTX_CORE]
    test r12, r12
    jz .done
    mov rbx, rdi                ; c
    ; free bufs[1..63]
    mov r13d, 1
.lb:
    imul rax, r13, SZ_BUF
    lea r14, [r12 + CR_BUFS + rax]
    cmp dword [r14 + BUF_IS_GTT], 0
    je .b_vram
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r14 + BUF_GTT]
    call PLT.fermi_gtt_free
    jmp .b_nxt
.b_vram:
    mov rsi, [r14 + BUF_VA]
    test rsi, rsi
    jz .b_cpu
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.b_cpu:
    mov rdi, [r14 + BUF_CPU]
    call PLT.free
.b_nxt:
    inc r13d
    cmp r13d, FGL_MAX_BUFS
    jb .lb
    ; free vaos[1..31].pk_va
    mov r13d, 1
.lv:
    imul rax, r13, SZ_VAO
    mov rsi, [r12 + CR_VAOS + rax + VAO_PK_VA]
    test rsi, rsi
    jz .v_nxt
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.v_nxt:
    inc r13d
    cmp r13d, FGL_MAX_VAOS
    jb .lv
    ; free sh[1..31].src
    mov r13d, 1
.ls:
    imul rax, r13, SZ_SH
    mov rdi, [r12 + CR_SH + rax + SH_SRC]
    call PLT.free
    inc r13d
    cmp r13d, FGL_MAX_SH
    jb .ls
    ; free texs[1..63].l0_rgba & cube_faces[0..5]
    mov r13d, 1
.lt:
    imul rax, r13, SZ_TEX
    lea r14, [r12 + CR_TEXS + rax]
    mov rdi, [r14 + TX_L0]
    call PLT.free
    xor r15d, r15d
.lf:
    mov rdi, [r14 + TX_CUBEF + r15*8]
    call PLT.free
    inc r15d
    cmp r15d, 6
    jb .lf
    inc r13d
    cmp r13d, FGL_MAX_TEX
    jb .lt
    mov rdi, r12
    call PLT.free
    mov qword [rbx + CTX_CORE], 0
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_core_destroy

plfunc _c33_tgt_buf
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
pendfunc _c33_tgt_buf

include 'libgl_core33_p2.inc'
include 'libgl_core33_p3.inc'
include 'libgl_core33_p4.inc'
include 'libgl_core33_p5.inc'
pic_noexec_stack

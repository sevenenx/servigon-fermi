; =============================================================================
; libgl_fbo33.asm - 100% Pure FASM2 Core Textures, Mips, Cube, DXT, FBO & MSAA
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn malloc
extrn free
extrn memset
extrn memcpy
extrn fermi_adv_tile_mode
extrn fermi_bl_alloc
extrn fermi_tex_upload_cube
extrn fermi_tex_upload_dxt
extrn fermi_tex_upload_mips
extrn fermi_tex_create_rt_view
extrn fermi_adv_resolve_msaa4
extrn fermi_dma_copy
extrn fglx_cur
extrn fgl_core_get
extrn fgl_core_flush
extrn fgl_upload_px
extrn fgl_upload_rgtc

section '.text' executable align 16

pfunc glGenTextures
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov rbx, rax
    xor r14d, r14d
.li:
    cmp r14d, r12d
    jge .done
    mov dword [r13 + r14*4], 0
    mov ecx, 1
.lj:
    imul rax, rcx, SZ_TEX
    lea rdi, [rbx + CR_TEXS + rax]
    cmp dword [rdi + TX_USED], 0
    je .found
    inc ecx
    cmp ecx, FGL_MAX_TEX
    jb .lj
    jmp .ni
.found:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_TEX
    call PLT.memset
    pop rdi
    pop rcx
    mov dword [rdi + TX_USED], 1
    mov dword [rdi + TX_LIN], 1
    mov [r13 + r14*4], ecx
.ni:
    inc r14d
    jmp .li
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGenTextures

pfunc glDeleteTextures
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12d, edi
    mov r13, rsi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    mov rbx, rax
    xor r14d, r14d
.li:
    cmp r14d, r12d
    jge .done
    mov eax, [r13 + r14*4]
    test eax, eax
    jz .ni
    cmp eax, FGL_MAX_TEX
    jae .ni
    imul rax, rax, SZ_TEX
    lea r15, [rbx + CR_TEXS + rax]
    mov rdi, [r15 + TX_L0]
    call PLT.free
    xor ecx, ecx
.lf:
    push rcx
    sub rsp, 8
    mov rdi, [r15 + TX_CUBEF + rcx*8]
    call PLT.free
    add rsp, 8
    pop rcx
    inc ecx
    cmp ecx, 6
    jb .lf
    mov rdi, r15
    xor esi, esi
    mov edx, SZ_TEX
    call PLT.memset
.ni:
    inc r14d
    jmp .li
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDeleteTextures

pfunc glActiveTexture
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    sub ebx, GL_TEXTURE0
    cmp ebx, 8
    jae .r
    mov [rax + CR_AUNIT], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glActiveTexture

pfunc glBindTexture
    push rbx
    push r12
    mov ebx, edi                ; target
    mov r12d, esi               ; id
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp r12d, FGL_MAX_TEX
    jae .r
    mov ecx, [rax + CR_AUNIT]
    cmp ebx, GL_TEXTURE_CUBE_MAP
    je .cube
    mov [rax + CR_BTEX + rcx*4], r12d
    jmp .set_t
.cube:
    mov [rax + CR_BCUBE + rcx*4], r12d
.set_t:
    test r12d, r12d
    jz .r
    imul rcx, r12, SZ_TEX
    cmp dword [rax + CR_TEXS + rcx + TX_TGT], 0
    jne .r
    mov [rax + CR_TEXS + rcx + TX_TGT], ebx
.r: pop r12
    pop rbx
    pret
pendfunc glBindTexture

include 'libgl_fbo33_p2.inc'
include 'libgl_fbo33_p3.inc'
include 'libgl_fbo33_p4.inc'
pic_noexec_stack

; =============================================================================
; libgl_prog33.asm - 100% Pure FASM2 Core Shaders, Programs, Uniforms & UBOs
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gl_defs.inc'
include 'gl_structs.inc'

extrn malloc
extrn free
extrn memset
extrn memcpy
extrn strlen
extrn strcmp
extrn fermi_load_code
extrn fsc_compile_glsl
extrn fglx_cur
extrn fgl_core_get
extrn glXCreateContext

section '.rodata' align 8
plobj k_ext0
    db 'GL_ARB_vertex_array_object', 0
pendobj k_ext0
plobj k_ext1
    db 'GL_ARB_uniform_buffer_object', 0
pendobj k_ext1
plobj k_ext2
    db 'GL_ARB_framebuffer_object', 0
pendobj k_ext2
plobj k_ext3
    db 'GL_ARB_draw_instanced', 0
pendobj k_ext3
plobj k_ext4
    db 'GL_ARB_texture_multisample', 0
pendobj k_ext4
plobj k_ext5
    db 'GL_EXT_texture_compression_s3tc', 0
pendobj k_ext5
plobj k_ext6
    db 'GL_ARB_separate_shader_objects', 0
pendobj k_ext6
plobj k_ext7
    db 'GL_ARB_explicit_attrib_location', 0
pendobj k_ext7
plobj k_ext8
    db 'GL_ARB_compute_shader', 0
pendobj k_ext8
plobj k_ext9
    db 'GL_ARB_shader_storage_buffer_object', 0
pendobj k_ext9
plobj k_ext10
    db 'GL_ARB_buffer_storage', 0
pendobj k_ext10
plobj k_ext11
    db 'GL_ARB_multi_draw_indirect', 0
pendobj k_ext11
plobj k_ext12
    db 'GL_ARB_texture_storage', 0
pendobj k_ext12
plobj k_ext13
    db 'GL_ARB_texture_float', 0
pendobj k_ext13
plobj k_ext14
    db 'GL_ARB_texture_compression_rgtc', 0
pendobj k_ext14
plobj k_ext15
    db 'GL_ARB_copy_image', 0
pendobj k_ext15
plobj k_ext16
    db 'GL_ARB_sync', 0
pendobj k_ext16
plobj k_ext17
    db 'GL_ARB_timer_query', 0
pendobj k_ext17

align 4
plobj k_ext_tbl
    dd k_ext0  - k_ext_tbl, k_ext1  - k_ext_tbl, k_ext2  - k_ext_tbl
    dd k_ext3  - k_ext_tbl, k_ext4  - k_ext_tbl, k_ext5  - k_ext_tbl
    dd k_ext6  - k_ext_tbl, k_ext7  - k_ext_tbl, k_ext8  - k_ext_tbl
    dd k_ext9  - k_ext_tbl, k_ext10 - k_ext_tbl, k_ext11 - k_ext_tbl
    dd k_ext12 - k_ext_tbl, k_ext13 - k_ext_tbl, k_ext14 - k_ext_tbl
    dd k_ext15 - k_ext_tbl, k_ext16 - k_ext_tbl, k_ext17 - k_ext_tbl
pendobj k_ext_tbl

section '.text' executable align 16

pfunc glXCreateContextAttribsARB
    xor esi, esi
    call PLT.glXCreateContext
    pret
pendfunc glXCreateContextAttribsARB

pfunc glGetIntegerv
    test rsi, rsi
    jz .r
    cmp edi, GL_MAJOR_VERSION
    je .v4
    cmp edi, GL_MINOR_VERSION
    je .v5
    cmp edi, GL_NUM_EXTENSIONS
    je .v18
    cmp edi, GL_MAX_SAMPLES
    je .v4
    cmp edi, GL_MAX_COLOR_ATTACHMENTS
    je .v4
    cmp edi, GL_MAX_DRAW_BUFFERS
    je .v4
    cmp edi, GL_MAX_TEXTURE_IMG_UNITS
    je .v8
    mov dword [rsi], 0
    pret
.v4: mov dword [rsi], 4
    pret
.v5: mov dword [rsi], 5
    pret
.v8: mov dword [rsi], 8
    pret
.v18: mov dword [rsi], 18
.r: pret
pendfunc glGetIntegerv

pfunc glGetStringi
    cmp edi, GL_EXTENSIONS
    jne .null
    cmp esi, 18
    jae .null
    lea rax, [k_ext_tbl]
    movsxd rcx, dword [rax + rsi*4]
    add rax, rcx
    pret
.null:
    xor eax, eax
    pret
pendfunc glGetStringi

pfunc glCreateShader
    push rbx
    push r12
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .z
    mov r12, rax
    mov ecx, 1
.l:
    imul rax, rcx, SZ_SH
    lea rdi, [r12 + CR_SH + rax]
    cmp dword [rdi + SH_USED], 0
    je .ok
    inc ecx
    cmp ecx, FGL_MAX_SH
    jb .l
.z: xor eax, eax
    jmp .r
.ok:
    mov dword [rdi + SH_TYPE], ebx
    mov qword [rdi + SH_SRC], 0
    mov dword [rdi + SH_COMP], 0
    mov dword [rdi + SH_USED], 1
    mov eax, ecx
.r: pop r12
    pop rbx
    pret
pendfunc glCreateShader

include 'libgl_prog33_p2.inc'
include 'libgl_prog33_p3.inc'
pic_noexec_stack

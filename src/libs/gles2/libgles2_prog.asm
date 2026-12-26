; =============================================================================
; libgles2_prog.asm - Pure FASM2 GLSL ES Shaders, Programs & Uniforms
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gles2_defs.inc'

extrn calloc
extrn malloc
extrn free
extrn memcpy
extrn strlen
extrn strcmp
extrn strncpy
extrn fgl_get_current_ctx
extrn fsc_compile_glsl
extrn fsc_find_attr
extrn fermi_load_code

section '.rodata' align 8
plobj k_u_mvp
    db 'u_mvp', 0
pendobj k_u_mvp
plobj k_u_model
    db 'u_model', 0
pendobj k_u_model
plobj k_u_texw
    db 'u_tex_weight', 0
pendobj k_u_texw
plobj k_u_spec
    db 'u_specular', 0
pendobj k_u_spec
plobj k_u_alpha
    db 'u_alpha', 0
pendobj k_u_alpha
plobj k_u_light
    db 'u_light', 0
pendobj k_u_light
plobj k_u_cam
    db 'u_cam', 0
pendobj k_u_cam

section '.text' executable align 16

pfunc glCreateShader
    push rbx
    push r12
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov r12, rax
    mov eax, [r12 + CTX_NEXT_SHDR]
    lea ecx, [rax + 1]
    mov [r12 + CTX_NEXT_SHDR], ecx
    xor edx, edx
    mov ecx, FGL_MAX_SHDRS - 1
    div ecx
    inc edx
    mov eax, edx
    shl rax, 5
    push rdx
    sub rsp, 8
    mov rdi, [r12 + CTX_SHDRS + rax + SHDR_SRC]
    call PLT.free
    mov rax, [rsp + 8]
    shl rax, 5
    mov rdi, [r12 + CTX_SHDRS + rax + SHDR_PROG]
    call PLT.free
    add rsp, 8
    pop rdx
    mov eax, edx
    shl rax, 5
    lea rcx, [r12 + CTX_SHDRS + rax]
    mov qword [rcx], 0
    mov qword [rcx + 8], 0
    mov qword [rcx + 16], 0
    mov qword [rcx + 24], 0
    mov [rcx + SHDR_TYPE], ebx
    mov eax, edx
.done:
    pop r12
    pop rbx
    pret
pendfunc glCreateShader

pfunc glShaderSource
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [rsp]=s, [rsp+4]=cnt, [rsp+8]=str, [rsp+16]=len, [rsp+24]=buf, [rsp+32]=c
    mov [rsp], edi
    mov [rsp + 4], esi
    mov [rsp + 8], rdx
    mov [rsp + 16], rcx
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov [rsp + 32], rax
    mov eax, [rsp]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_SHDRS
    jae .done
    cmp qword [rsp + 8], 0
    je .done
    xor r12d, r12d              ; tot = 0
    xor r13d, r13d              ; i = 0
.p1:
    cmp r13d, [rsp + 4]
    jge .alloc
    mov rax, [rsp + 16]
    test rax, rax
    jz .p1_len
    mov eax, [rax + r13*4]
    test eax, eax
    js .p1_len
    movsxd rax, eax
    jmp .p1_add
.p1_len:
    mov rax, [rsp + 8]
    mov rdi, [rax + r13*8]
    call PLT.strlen
.p1_add:
    add r12, rax
    inc r13d
    jmp .p1
.alloc:
    lea rdi, [r12 + 1]
    call PLT.malloc
    test rax, rax
    jz .done
    mov [rsp + 24], rax
    xor r12d, r12d              ; pos = 0
    xor r13d, r13d              ; i = 0
.p2:
    cmp r13d, [rsp + 4]
    jge .fin
    mov rax, [rsp + 16]
    test rax, rax
    jz .p2_len
    mov eax, [rax + r13*4]
    test eax, eax
    js .p2_len
    movsxd r14, eax
    jmp .p2_cp
.p2_len:
    mov rax, [rsp + 8]
    mov rdi, [rax + r13*8]
    call PLT.strlen
    mov r14, rax
.p2_cp:
    mov rdi, [rsp + 24]
    add rdi, r12
    mov rax, [rsp + 8]
    mov rsi, [rax + r13*8]
    mov rdx, r14
    call PLT.memcpy
    add r12, r14
    inc r13d
    jmp .p2
.fin:
    mov rax, [rsp + 24]
    mov byte [rax + r12], 0
    mov r15, [rsp + 32]
    mov eax, [rsp]
    shl rax, 5
    lea rbx, [r15 + CTX_SHDRS + rax]
    mov rdi, [rbx + SHDR_SRC]
    call PLT.free
    mov rax, [rsp + 24]
    mov [rbx + SHDR_SRC], rax
.done:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glShaderSource

include 'libgles2_prog_p2.inc'
include 'libgles2_prog_p3.inc'
include 'libgles2_prog_p4.inc'
pic_noexec_stack

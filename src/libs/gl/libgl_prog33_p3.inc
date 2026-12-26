; =============================================================================
; libgl_prog33_p3.inc - Program Creation, Linking, Uniforms & UBO/SSBO Binding
; =============================================================================

pfunc glCreateProgram
    push rbx
    sub rsp, 8
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .z
    mov rbx, rax
    mov ecx, 1
.l:
    imul rax, rcx, SZ_PROG
    lea rdi, [rbx + CR_PROGS + rax]
    cmp dword [rdi + PR_USED], 0
    je .ok
    inc ecx
    cmp ecx, FGL_MAX_PROGS
    jb .l
.z: xor eax, eax
    jmp .r
.ok:
    push rcx
    push rdi
    xor esi, esi
    mov edx, SZ_PROG
    call PLT.memset
    pop rdi
    pop rax
    mov dword [rdi + PR_USED], 1
.r: add rsp, 8
    pop rbx
    pret
pendfunc glCreateProgram

pfunc glAttachShader
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGL_MAX_PROGS
    jae .r
    test r12d, r12d
    jz .r
    cmp r12d, FGL_MAX_SH
    jae .r
    imul rcx, r12, SZ_SH
    mov edx, [rax + CR_SH + rcx + SH_TYPE]
    imul rcx, rbx, SZ_PROG
    lea rcx, [rax + CR_PROGS + rcx]
    cmp edx, GL_VERTEX_SHADER
    je .vs
    cmp edx, GL_FRAGMENT_SHADER
    je .fs
    cmp edx, GL_COMPUTE_SHADER
    jne .r
    mov [rcx + PR_CS_ID], r12d
    jmp .r
.vs: mov [rcx + PR_VS_ID], r12d
    jmp .r
.fs: mov [rcx + PR_FS_ID], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glAttachShader

pfunc glLinkProgram
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r12d, r12d
    jz .done
    cmp r12d, FGL_MAX_PROGS
    jae .done
    mov r13, rax                ; k
    imul rax, r12, SZ_PROG
    lea r14, [r13 + CR_PROGS + rax] ; pr
    cmp dword [r14 + PR_USED], 0
    je .done
    mov eax, [r14 + PR_CS_ID]
    test eax, eax
    jz .gfx
    imul rax, rax, SZ_SH
    mov rdi, [r13 + CR_SH + rax + SH_SRC]
    test rdi, rdi
    jz .gfx
    mov esi, FSC_STAGE_COMP
    xor edx, edx
    lea rcx, [r14 + PR_CS]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r14 + PR_CS]
    mov rdx, [r14 + PR_CS + FP_BYTES]
    lea rcx, [r14 + PR_CS_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .done
    lea rdi, [r14 + PR_VP]
    lea rsi, [r14 + PR_CS]
    mov edx, SZ_FSC_PROG
    call PLT.memcpy
    mov eax, [r14 + PR_CS + FP_CB0B]
    add eax, 3
    shr eax, 2
    mov [r14 + PR_VP_CBW], eax
    mov dword [r14 + PR_IS_COMP], 1
    mov dword [r14 + PR_LINKED], 1
    jmp .done
.gfx:
    mov eax, [r14 + PR_VS_ID]
    test eax, eax
    jz .done
    mov ecx, [r14 + PR_FS_ID]
    test ecx, ecx
    jz .done
    imul rax, rax, SZ_SH
    mov rdi, [r13 + CR_SH + rax + SH_SRC]
    test rdi, rdi
    jz .done
    imul rcx, rcx, SZ_SH
    cmp qword [r13 + CR_SH + rcx + SH_SRC], 0
    je .done
    mov esi, FSC_STAGE_VP
    xor edx, edx
    lea rcx, [r14 + PR_VP]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
    mov eax, [r14 + PR_FS_ID]
    imul rax, rax, SZ_SH
    mov rdi, [r13 + CR_SH + rax + SH_SRC]
    mov esi, FSC_STAGE_FP
    lea rdx, [r14 + PR_VP]
    lea rcx, [r14 + PR_FP]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r14 + PR_VP]
    mov rdx, [r14 + PR_VP + FP_BYTES]
    lea rcx, [r14 + PR_VP_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .done
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r14 + PR_FP]
    mov rdx, [r14 + PR_FP + FP_BYTES]
    lea rcx, [r14 + PR_FP_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .done
    mov eax, [r14 + PR_VP + FP_CB0B]
    add eax, 3
    shr eax, 2
    mov [r14 + PR_VP_CBW], eax
    mov eax, [r14 + PR_FP + FP_CB0B]
    add eax, 3
    shr eax, 2
    mov [r14 + PR_FP_CBW], eax
    mov dword [r14 + PR_LINKED], 1
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glLinkProgram

include 'libgl_prog33_p4.inc'

; =============================================================================
; libgles2_prog_p3b.inc - glLinkProgram GLSL->sm_21 JIT Compiler & Loader
; =============================================================================

pfunc glLinkProgram
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    cmp ebx, FGL_MAX_PROGS
    jae .done
    mov r12, rax                ; c
    imul rax, rbx, SZ_FGL_PROG
    lea rbx, [r12 + CTX_PROGS + rax] ; pr
    xor r13d, r13d
    mov eax, [rbx + PROG_VS_ID]
    cmp eax, FGL_MAX_SHDRS
    jae .chk_fs
    shl rax, 5
    lea r13, [r12 + CTX_SHDRS + rax]
.chk_fs:
    xor r14d, r14d
    mov eax, [rbx + PROG_FS_ID]
    cmp eax, FGL_MAX_SHDRS
    jae .chk_src
    shl rax, 5
    lea r14, [r12 + CTX_SHDRS + rax]
.chk_src:
    test r13, r13
    jz .link_noop
    test r14, r14
    jz .link_noop
    cmp qword [r13 + SHDR_SRC], 0
    je .link_noop
    cmp qword [r14 + SHDR_SRC], 0
    je .link_noop
    mov rdi, [rbx + PROG_VP]
    call PLT.free
    mov rdi, [rbx + PROG_FP]
    call PLT.free
    mov edi, 1
    mov esi, SZ_FSC_PROG
    call PLT.calloc
    mov [rbx + PROG_VP], rax
    mov edi, 1
    mov esi, SZ_FSC_PROG
    call PLT.calloc
    mov [rbx + PROG_FP], rax
    mov rcx, [rbx + PROG_VP]
    test rcx, rcx
    jz .done
    test rax, rax
    jz .done
    mov rdi, [r13 + SHDR_SRC]
    mov esi, FSC_STAGE_VP
    xor edx, edx
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
    mov rdi, [r14 + SHDR_SRC]
    mov esi, FSC_STAGE_FP
    mov rdx, [rbx + PROG_VP]
    mov rcx, [rbx + PROG_FP]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .done
    mov rdi, [r12 + CTX_GPU]
    mov rsi, [rbx + PROG_VP]
    mov rdx, [rsi + FSC_BYTES]
    lea rcx, [rbx + PROG_VP_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .done
    mov rdi, [r12 + CTX_GPU]
    mov rsi, [rbx + PROG_FP]
    mov rdx, [rsi + FSC_BYTES]
    lea rcx, [rbx + PROG_FP_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .done
    mov rax, [rbx + PROG_VP]
    mov ecx, [rax + FSC_GPR]
    mov [rbx + PROG_VP_GPR], ecx
    mov rdx, [rbx + PROG_FP]
    mov ecx, [rdx + FSC_GPR]
    mov [rbx + PROG_FP_GPR], ecx
    mov dword [rbx + PROG_N_UNIFS], 0
    mov rdi, rbx
    mov rsi, rax
    xor edx, edx
    call _add_unifs
    mov rdi, rbx
    mov rsi, [rbx + PROG_FP]
    mov edx, 1
    call _add_unifs
    mov rax, [rbx + PROG_VP]
    mov rdx, [rbx + PROG_FP]
    xor ecx, ecx
    cmp dword [rax + FSC_N_VARYS], 0
    jne .cust1
    cmp dword [rdx + FSC_N_UNIFS], 0
    je .set_cust
.cust1:
    mov ecx, 1
.set_cust:
    mov [rbx + PROG_USE_CUSTOM], ecx
.link_noop:
    mov dword [rbx + PROG_LINKED], 1
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glLinkProgram

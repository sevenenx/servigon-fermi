; =============================================================================
; libegl_gbm_ext_p3.inc - glEGLImageTargetTexture2DOES & fegl_swap_gbm_surface
; =============================================================================

pfunc glEGLImageTargetTexture2DOES
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=&slot arg, [rsp+8]=tid, [rsp+16]=slot
    mov rbx, rsi                ; im
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov r12, rax                ; c
    test rbx, rbx
    jz .done
    cmp dword [rbx + IMG_MAGIC], FEGL_IMG_MAGIC
    jne .done
    cmp qword [rbx + IMG_MAP_PTR], 0
    je .done
    mov eax, [r12 + CTX_BOUND_TEX]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_OBJS
    jae .done
    mov [rsp + 8], eax
    mov eax, [rbx + IMG_W]
    mov ecx, [rbx + IMG_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .done
    mov r13, rax                ; rgba
    mov r14, [rbx + IMG_MAP_PTR]
    mov eax, [rbx + IMG_OFFSET]
    add r14, rax                ; base
    mov r15d, [rbx + IMG_H]
    mov r8d, [rbx + IMG_W]
    mov r9d, [rbx + IMG_PITCH]
    xor ecx, ecx                ; y = 0
    mov rdi, r13                ; dst row ptr
.yloop:
    cmp ecx, r15d
    jae .upload
    xor edx, edx                ; x = 0
.xloop:
    cmp edx, r8d
    jae .ynext
    mov eax, [r14 + rdx*4]
    bswap eax
    shr eax, 8
    or eax, 0xFF000000
    mov [rdi + rdx*4], eax
    inc edx
    jmp .xloop
.ynext:
    add r14, r9
    lea rdi, [rdi + r8*4]
    inc ecx
    jmp .yloop
.upload:
    mov dword [rsp + 16], 0
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [r12 + CTX_ST3D]
    mov edx, [rbx + IMG_W]
    mov ecx, [rbx + IMG_H]
    mov r8, r13
    mov r9d, 1
    lea rax, [rsp + 16]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    test eax, eax
    jnz .free_px
    mov eax, [rsp + 8]
    shl rax, 4
    mov ecx, [rsp + 16]
    mov [r12 + CTX_TEXS + rax + TEX_SLOT], ecx
    mov ecx, [rbx + IMG_W]
    mov [r12 + CTX_TEXS + rax + TEX_W], ecx
    mov ecx, [rbx + IMG_H]
    mov [r12 + CTX_TEXS + rax + TEX_H], ecx
    mov dword [r12 + CTX_TEXS + rax + TEX_VALID], 1
.free_px:
    mov rdi, r13
    call PLT.free
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glEGLImageTargetTexture2DOES

pfunc fegl_swap_gbm_surface
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    test rdi, rdi
    jz .err
    test rsi, rsi
    jz .err
    cmp dword [rsi + GS_MAGIC], FGBM_SURF_MAGIC
    jne .err
    mov rbx, rdi                ; c
    mov r12, rsi                ; gs
    mov r13, rdx                ; prime
    mov r14d, [r12 + GS_BACK]   ; bi
    mov eax, r14d
    xor eax, 1
    cmp dword [r12 + GS_LOCKED + r14*4], 0
    je .got_bi
    cmp dword [r12 + GS_LOCKED + rax*4], 0
    jne .got_bi
    mov r14d, eax
.got_bi:
    mov r15, [r12 + GS_BOS + r14*8]
    test r15, r15
    jz .err
    cmp qword [r15 + GB_CPU_PTR], 0
    je .err
    cmp dword [r13 + PRIME_READY], 0
    jne .pres
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r13
    mov edx, [r12 + GS_W]
    mov ecx, [r15 + GB_STRIDE]
    shr ecx, 2
    mov r8d, [r12 + GS_H]
    xor r9d, r9d
    lea rax, [rbx + CTX_SHADER_DIR]
    mov [rsp], rax
    call PLT.fermi_prime_init
.pres:
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r13
    mov rdx, [rbx + CTX_ST3D + ST3D_FB_VA]
    mov rcx, [r15 + GB_CPU_PTR]
    call PLT.fermi_prime_present_xrgb
    mov [r12 + GS_FRONT], r14d
    xor r14d, 1
    mov [r12 + GS_BACK], r14d
    xor eax, eax
    jmp .done
.err:
    mov eax, -1
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fegl_swap_gbm_surface

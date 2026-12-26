; =============================================================================
; libgl_core33_p6b.inc - _queue_core_draw (Part 2: Sampler Units, UBOs & Prim)
; =============================================================================

    ; Texture units 0..7
    xor r15d, r15d              ; u
.lu:
    xor ecx, ecx                ; want_cube = 0
    xor edx, edx                ; s = 0
    mov r8d, [r13 + PR_FP + FP_NUNIFS]
.ls:
    cmp edx, r8d
    jae .lu_bind
    imul rax, rdx, SZ_FSC_VAR
    lea r9, [r13 + PR_FP + FP_UNIFS + rax]
    cmp byte [r9 + FV_KIND], FSC_VK_SAMP
    jne .ls_n
    movzx eax, word [r9 + FV_SLOT]
    cmp eax, r15d
    jne .ls_n
    cmp byte [r9 + FV_TYPE], FSC_TY_SAMPCUBE
    jne .ls_n
    mov ecx, 1
.ls_n:
    inc edx
    jmp .ls
.lu_bind:
    test ecx, ecx
    jz .use_2d
    mov eax, [r12 + CR_BCUBE + r15*4]
    jmp .have_tid
.use_2d:
    mov eax, [r12 + CR_BTEX + r15*4]
.have_tid:
    test eax, eax
    jz .no_tex
    imul rax, rax, SZ_TEX
    lea rsi, [r12 + CR_TEXS + rax]
    mov rdi, rbx
    call PLT.fgl_tex_ensure_tic
    jmp .st_tu
.no_tex:
    mov eax, -1
.st_tu:
    mov [r14 + AD_TU + r15*4], eax
    inc r15d
    cmp r15d, 8
    jb .lu
    ; UBOs 0..3
    xor ecx, ecx
.lubo:
    mov rax, [r12 + CR_UBOVA + rcx*8]
    mov [r14 + AD_VUBO + rcx*8], rax
    mov [r14 + AD_FUBO + rcx*8], rax
    mov eax, [r12 + CR_UBOSZ + rcx*4]
    mov [r14 + AD_VUSZ + rcx*4], eax
    mov [r14 + AD_FUSZ + rcx*4], eax
    inc ecx
    cmp ecx, 4
    jb .lubo
    mov eax, [r12 + CR_DFNC]
    mov [r14 + AD_DFNC], eax
    mov ecx, [rsp + 0]          ; mode
    mov eax, 1
    cmp ecx, GL_LINES
    je .st_pr
    mov eax, 5
    cmp ecx, GL_TRIANGLE_STRIP
    je .st_pr
    mov eax, 4
.st_pr:
    mov [r14 + AD_PRIM], eax
    mov eax, [rsp + 16]         ; inst
    cmp eax, 1
    jg .st_in
    mov eax, 1
.st_in:
    mov [r14 + AD_INST], eax
    mov dword [rbx + CTX_DIRTY], 1
.done:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _queue_core_draw

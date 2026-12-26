; =============================================================================
; libgl_core33_p7.inc - glDraw* Entry Points & fgl_core_flush (Lazy Detile)
; =============================================================================

pfunc glDrawArrays
    xor ecx, ecx
    mov r8d, 1
    call _queue_core_draw
    pret
pendfunc glDrawArrays

pfunc glDrawArraysInstanced
    mov r8d, ecx
    xor ecx, ecx
    call _queue_core_draw
    pret
pendfunc glDrawArraysInstanced

pfunc glDrawElements
    mov edx, esi
    xor esi, esi
    mov ecx, 1
    mov r8d, 1
    call _queue_core_draw
    pret
pendfunc glDrawElements

pfunc glDrawElementsInstanced
    mov edx, esi
    xor esi, esi
    mov ecx, 1
    call _queue_core_draw
    pret
pendfunc glDrawElementsInstanced

pfunc fgl_core_flush
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 160                ; [0..15]=arg7, [16..151]=fermi_adv_pass_t p (136B)
    test rdi, rdi
    jz .zero
    mov r12, [rdi + CTX_CORE]
    test r12, r12
    jz .zero
    cmp dword [r12 + CR_N_ADV], 0
    jne .run
    cmp dword [rdi + CTX_CLEAR_MASK], 0
    je .zero
.run:
    mov rbx, rdi                ; c
    mov r13d, esi               ; detile_default
    lea rdi, [rsp + 16]
    xor esi, esi
    mov edx, SZ_ADVP
    call PLT.memset
    mov r14d, [r12 + CR_BFBO]   ; fbo
    test r14d, r14d
    jz .def_fbo
    imul rax, r14, SZ_FBO
    lea rcx, [r12 + CR_FBOS + rax] ; f
    cmp dword [rcx + FBO_USED], 0
    je .def_fbo
    mov eax, [rcx + FBO_W]
    test eax, eax
    jnz .fw
    mov eax, [rbx + CTX_RT_W]
.fw:
    mov [rsp + 16 + AP_W], eax
    mov eax, [rcx + FBO_H]
    test eax, eax
    jnz .fh
    mov eax, [rbx + CTX_WIN_H]
.fh:
    mov [rsp + 16 + AP_H], eax
    mov eax, [rcx + FBO_NDB]
    mov [rsp + 16 + AP_NRT], eax
    mov eax, [rcx + FBO_MSAA4]
    mov [rsp + 16 + AP_MSAA], eax
    mov edx, [rcx + FBO_DTEX]
    test edx, edx
    jz .mrt
    cmp dword [rcx + FBO_CTEX], 0
    jne .mrt
    cmp dword [rcx + FBO_CRBO], 0
    jne .mrt
    mov dword [rsp + 16 + AP_NRT], 1
    imul rax, rdx, SZ_TEX
    mov rax, [r12 + CR_TEXS + rax + TX_BLVA]
    mov [rsp + 16 + AP_RTVA], rax
    mov dword [rsp + 16 + AP_RTFMT], FERMI_RT_FMT_R32F
    jmp .set_st
.mrt:
    xor edx, edx                ; i = 0
    mov r8d, [rsp + 16 + AP_NRT]
.lmrt:
    cmp edx, r8d
    jae .set_st
    mov eax, [rcx + FBO_CRBO + rdx*4]
    test eax, eax
    jz .mrt_tex
    imul rax, rax, SZ_RBO
    mov rax, [r12 + CR_RBOS + rax + RBO_BLVA]
    mov [rsp + 16 + AP_RTVA + rdx*8], rax
    jmp .mrt_n
.mrt_tex:
    mov eax, [rcx + FBO_CTEX + rdx*4]
    test eax, eax
    jz .mrt_n
    imul rax, rax, SZ_TEX
    mov r9, [r12 + CR_TEXS + rax + TX_BLVA]
    mov [rsp + 16 + AP_RTVA + rdx*8], r9
    mov eax, [r12 + CR_TEXS + rax + TX_FMT]
    mov [rsp + 16 + AP_RTFMT + rdx*4], eax
.mrt_n:
    inc edx
    jmp .lmrt
.def_fbo:
    mov eax, [rbx + CTX_RT_W]
    mov [rsp + 16 + AP_W], eax
    mov eax, [rbx + CTX_WIN_H]
    mov [rsp + 16 + AP_H], eax
    mov dword [rsp + 16 + AP_NRT], 1
    mov qword [rsp + 16 + AP_RTVA], FERMI_VA_TILED_RT
.set_st:
    mov eax, [r12 + CR_STEN]
    mov [rsp + 16 + AP_Z24], eax
    mov [rsp + 16 + AP_STEN], eax
    mov eax, [r12 + CR_SFNC]
    mov [rsp + 16 + AP_SFNC], eax
    mov eax, [r12 + CR_SREF]
    mov [rsp + 16 + AP_SREF], eax
    mov eax, [r12 + CR_SMSK]
    mov [rsp + 16 + AP_SMSK], eax
    mov eax, [r12 + CR_SWMK]
    mov [rsp + 16 + AP_SWMK], eax
    mov eax, [r12 + CR_SFL]
    mov [rsp + 16 + AP_SFL], eax
    mov eax, [r12 + CR_SZF]
    mov [rsp + 16 + AP_SZF], eax
    mov eax, [r12 + CR_SZP]
    mov [rsp + 16 + AP_SZP], eax
    movups xmm0, [rbx + CTX_CLEAR_COL]
    movups [rsp + 16 + AP_CLR], xmm0
    mov eax, [rbx + CTX_CLEAR_MASK]
    mov [rsp + 16 + AP_CMK], eax
    mov eax, [r12 + CR_CST]
    mov [rsp + 16 + AP_CST], eax
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    lea rdx, [rsp + 16]
    lea rcx, [r12 + CR_ADVD]
    mov r8d, [r12 + CR_N_ADV]
    xor r9d, r9d
    call PLT.fermi_adv_render
    mov [rsp + 8], eax          ; rc
    test eax, eax
    jnz .clr_q
    test r14d, r14d
    jnz .clr_q
    test r13d, r13d
    jz .mark_dirty
    mov rdi, [rbx + CTX_GPU]
    mov rsi, [rsp + 16 + AP_RTVA]
    mov rdx, [rbx + CTX_ST3D + ST3D_FB_VA]
    mov ecx, [rsp + 16 + AP_W]
    mov r8d, [rsp + 16 + AP_H]
    mov r9d, 4
    mov qword [rsp], 0
    call PLT.fermi_adv_detile_rt
    mov dword [rbx + CTX_RT_DIRTY], 0
    jmp .clr_q
.mark_dirty:
    mov dword [rbx + CTX_RT_DIRTY], 1
.clr_q:
    mov dword [r12 + CR_N_ADV], 0
    mov dword [rbx + CTX_CLEAR_MASK], 0
    mov dword [rbx + CTX_DIRTY], 0
    mov eax, [rsp + 8]
    jmp .ret
.zero:
    xor eax, eax
.ret:
    add rsp, 160
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_core_flush

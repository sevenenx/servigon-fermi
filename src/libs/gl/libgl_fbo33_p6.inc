; =============================================================================
; libgl_fbo33_p6.inc - glBlitFramebuffer (Hardware MSAA4 Resolve & DMA Blit)
; =============================================================================

pfunc glBlitFramebuffer
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    mov r12, rax                ; k
    mov rdi, rbx
    xor esi, esi
    call PLT.fgl_core_flush
    mov eax, [r12 + CR_BRFBO]   ; rf
    test eax, eax
    jz .done
    imul rax, rax, SZ_FBO
    lea r13, [r12 + CR_FBOS + rax] ; &k->fbos[rf]
    mov r14d, [r12 + CR_BFBO]   ; df
    mov rcx, FERMI_VA_TILED_RT  ; dst_va
    mov r8d, [rbx + CTX_RT_W]   ; dw
    mov r9d, [rbx + CTX_WIN_H]  ; dh
    test r14d, r14d
    jz .chk_src
    imul rax, r14, SZ_FBO
    lea rdx, [r12 + CR_FBOS + rax]
    mov eax, [rdx + FBO_CTEX]
    test eax, eax
    jz .chk_src
    imul rax, rax, SZ_TEX
    mov rcx, [r12 + CR_TEXS + rax + TX_BLVA]
    mov r8d, [rdx + FBO_W]
    mov r9d, [rdx + FBO_H]
.chk_src:
    cmp dword [r13 + FBO_MSAA4], 0
    je .dma_src
    mov eax, [r13 + FBO_CRBO]
    test eax, eax
    jz .dma_src
    imul rax, rax, SZ_RBO
    mov rdx, [r12 + CR_RBOS + rax + RBO_BLVA]
    test rdx, rdx
    jz .dma_src
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    call PLT.fermi_adv_resolve_msaa4
    jmp .mark
.dma_src:
    mov eax, [r13 + FBO_CTEX]
    test eax, eax
    jz .done
    imul rax, rax, SZ_TEX
    mov rsi, [r12 + CR_TEXS + rax + TX_BLVA]
    test rsi, rsi
    jz .done
    lea eax, [r8d*4 + 63]
    and eax, -64
    lea edx, [r9d + 127]
    and edx, -128
    imul rax, rdx
    mov rdi, [rbx + CTX_GPU]
    mov rdx, rcx                ; dst_va
    mov rcx, rax                ; bytes
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
.mark:
    test r14d, r14d
    jnz .done
    mov dword [rbx + CTX_RT_DIRTY], 1
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBlitFramebuffer

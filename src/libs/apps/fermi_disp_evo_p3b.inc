; fermi_disp_evo_p3b.inc - EVO PIO cursor, HEAD0 RG, DMA check & free

    ; Live EVO PIO Cursor ch7 + HEAD0 RG/VBlank check
    mov rdi, rbx
    mov esi, 0x610270
    lea rdx, [r13 + ER_CURS_BEFORE]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x610270
    mov edx, [r13 + ER_CURS_BEFORE]
    or edx, 1
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    mov esi, 0x610270
    lea rdx, [r13 + ER_CURS_ACTIVE]
    call PLT.fermi_disp_rd32
    mov r14d, (240 shl 16) or 320
    mov rdi, rbx
    mov esi, 0x647084
    mov edx, r14d
    call PLT.fermi_disp_wr32
    mov [r13 + ER_CURS_POS], r14d
    mov rdi, rbx
    mov esi, 0x610270
    mov edx, [r13 + ER_CURS_BEFORE]
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    mov esi, 0x610270
    lea rdx, [r13 + ER_CURS_AFTER]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x616100
    lea rdx, [r13 + ER_HEAD0_RG_CTRL]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x616104
    lea rdx, [r13 + ER_HEAD0_RG_SIZE]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x616340
    lea rdx, [r13 + ER_HEAD0_VLINE]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x616344
    lea rdx, [r13 + ER_HEAD0_HLINE]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x610028
    lea rdx, [r13 + ER_VBLANK_MASK]
    call PLT.fermi_disp_rd32
    ; DMA flip readiness check + VRAM free
    mov rdi, rbx
    mov rsi, [r13 + ER_FB_VA0]
    mov rdx, [r13 + ER_FB_VA1]
    mov ecx, 4096
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .free_all
    mov dword [r13 + ER_FLIPS_OK], 2
.free_all:
    mov rdi, rbx
    mov rsi, [rsp + 792]
    call PLT.fermi_free
    mov rdi, rbx
    mov rsi, [r13 + ER_FB_VA1]
    call PLT.fermi_free
    mov rdi, rbx
    mov rsi, [r13 + ER_FB_VA0]
    call PLT.fermi_free
    xor eax, eax
    jmp .ret
.e4:
    mov eax, -4
    jmp .ret
.e3:
    mov eax, -3
    jmp .ret
.e2:
    mov eax, -2
    jmp .ret
.e1:
    mov eax, -1
.ret:
    add rsp, 824
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fevo_run_scanout_test

pic_noexec_stack

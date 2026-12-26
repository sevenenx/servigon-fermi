; =============================================================================
; vk_fermi_game_p3b.inc - Buffer->Image Upload (Part 2: Mips, Tex2D & DMA)
; =============================================================================
.at_done:
    mov [rsp + 120], eax        ; rc
    mov rdi, r15
    call PLT.free
    mov eax, [rsp + 120]
    test eax, eax
    jnz .ret
    mov eax, [rsp + 24 + FAT_TIC]
    mov [r12 + VKIM_TIC], eax
    mov rax, [rsp + 24 + FAT_BLVA]
    mov [r12 + VKIM_BL_VA], rax
    mov eax, [rsp + 24 + FAT_TILE]
    mov [r12 + VKIM_TILE], eax
    mov dword [r12 + VKIM_HAS_TIC], 1
    xor eax, eax
    jmp .ret
.chk_mips:
    mov eax, r13d
    imul rax, r14
    shl rax, 2
    mov [rsp + 112], rax        ; sz
    cmp dword [r12 + VKIM_MIPS], 1
    jbe .chk_samp
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .err
    mov r15, rax
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 104]
    mov rdx, r15
    mov rcx, [rsp + 112]
    call PLT.fermi_read
    lea rax, [rsp + 24]
    mov [rsp + 0], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, r13d
    mov ecx, r14d
    mov r8, r15
    mov r9d, [r12 + VKIM_MIPS]
    call PLT.fermi_tex_upload_mips
    jmp .at_done
.chk_samp:
    test dword [r12 + VKIM_USAGE], 0x04
    jz .dma
    mov rdi, [rsp + 112]
    call PLT.malloc
    test rax, rax
    jz .err
    mov r15, rax
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 104]
    mov rdx, r15
    mov rcx, [rsp + 112]
    call PLT.fermi_read
    lea rax, [r12 + VKIM_TIC]
    mov [rsp + 0], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, r13d
    mov ecx, r14d
    mov r8, r15
    mov r9d, 1
    call PLT.fermi_3d_upload_tex
    mov [rsp + 120], eax
    mov rdi, r15
    call PLT.free
    mov eax, [rsp + 120]
    test eax, eax
    jnz .ret
    mov dword [r12 + VKIM_HAS_TIC], 1
.dma:
    mov rdx, [r12 + VKIM_VA]
    test rdx, rdx
    jz .ok
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 104]
    mov rcx, [rsp + 112]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    jmp .ret
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_upload_buf_img

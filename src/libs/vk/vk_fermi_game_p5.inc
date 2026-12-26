; =============================================================================
; vk_fermi_game_p5.inc - Resolve (Lazy Detile), Blit, Game Stubs & Lookup
; =============================================================================

pfunc vk_fermi_exec_resolve
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rsi, rsi
    jz .err
    test rdx, rdx
    jz .err
    cmp qword [rsi + VKIM_BL_VA], 0
    je .err
    mov rbx, rdi                ; dev
    mov r12, rsi                ; src
    mov r13, rdx                ; dst
    mov r14d, ecx               ; w
    mov r15d, r8d               ; h
    mov esi, r14d
    mov edx, r15d
    call vk_fermi_ensure_3d
    test eax, eax
    jnz .err
    mov edi, r15d
    call PLT.fermi_adv_tile_mode
    mov ecx, eax                ; tm
    cmp qword [r13 + VKIM_BL_VA], 0
    jne .res
    mov [rsp], ecx
    lea edi, [r14 * 4 + 63]
    and edi, -64
    lea eax, [r15 + 127]
    and eax, -128
    imul rdi, rax
    call PLT.fermi_bl_alloc
    mov [r13 + VKIM_BL_VA], rax
    mov ecx, [rsp]
    mov [r13 + VKIM_TILE], ecx
.res:
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov rdx, [r12 + VKIM_BL_VA]
    mov rcx, [r13 + VKIM_BL_VA]
    mov r8d, r14d
    mov r9d, r15d
    call PLT.fermi_adv_resolve_msaa4
    test eax, eax
    jnz .ret
    cmp qword [r13 + VKIM_VA], 0
    je .ret
    mov dword [r13 + VKIM_BL_DIRTY], 1
    mov rcx, [r13 + VKIM_MEM]
    test rcx, rcx
    jz .ret
    mov [rcx + VKM_DIRTY_IMG], r13
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_exec_resolve

pfunc vk_fermi_exec_blit
    sub rsp, 16
    test rsi, rsi
    jz .err
    test rdx, rdx
    jz .err
    mov rax, [rsi + VKIM_BL_VA]
    test rax, rax
    jz .chk_dma
    cmp qword [rdx + VKIM_MEM], 0
    jne .detile
    mov [rdx + VKIM_BL_VA], rax
    mov eax, [rsi + VKIM_TILE]
    mov [rdx + VKIM_TILE], eax
    mov dword [rdx + VKIM_BL_DIRTY], 1
    xor eax, eax
    jmp .ret
.detile:
    mov r10, [rdx + VKIM_VA]
    test r10, r10
    jz .chk_dma
    mov r9d, [rsi + VKIM_TILE]
    mov [rsp], r9
    mov rdi, [rdi + VKD_GPU]
    mov rsi, rax                ; src->bl_va
    mov rdx, r10                ; dst->gpu_va
    ; ecx=w, r8d=h already set!
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    jmp .ret
.chk_dma:
    mov rax, [rsi + VKIM_VA]
    test rax, rax
    jz .ok
    mov r10, [rdx + VKIM_VA]
    test r10, r10
    jz .ok
    mov r9d, ecx
    mov r11d, r8d
    imul r9, r11
    shl r9, 2                   ; size = (size_t)w * h * 4
    mov rdi, [rdi + VKD_GPU]
    mov rsi, rax
    mov rdx, r10
    mov rcx, r9
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 16
    pret
.ok:
    xor eax, eax
    jmp .ret
pendfunc vk_fermi_exec_blit

plfunc vk_trim_cp
    pret
pendfunc vk_trim_cp

plfunc vk_get_dsl
    test rdx, rdx
    jz .done
    mov dword [rdx + 16], 1
.done:
    pret
pendfunc vk_get_dsl

plfunc vk_noop2
    pret
pendfunc vk_noop2

plfunc vk_noop3
    pret
pendfunc vk_noop3

pfunc vk_fermi_lookup_game_dev
    push rbx
    push r12
    mov rbx, rdi
    lea r12, [g_game_tbl]
.lp:
    mov rsi, [r12]
    test rsi, rsi
    jz .null
    mov rdi, rbx
    call PLT.strcmp
    test eax, eax
    jz .hit
    add r12, 16
    jmp .lp
.hit:
    mov rax, [r12 + 8]
    jmp .ret
.null:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_lookup_game_dev

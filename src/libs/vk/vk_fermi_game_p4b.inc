; =============================================================================
; vk_fermi_game_p4b.inc - Execute Advanced RenderPass (Shadow/MSAA4/RT Detile)
; =============================================================================

pfunc vk_fermi_exec_adv_rp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 200                ; [0..31]=args, [32..167]=p, [168]=clr, [176]=ds, [184]=cnt, [188]=tm
    mov rbx, rdi                ; dev
    mov r12, rsi                ; fb
    mov [rsp + 168], rdx        ; clr
    mov [rsp + 176], rcx        ; ds
    mov [rsp + 184], r8d        ; cnt
    mov r13, [r12 + VKFB_COLOR] ; im
    mov r14d, [r12 + VKFB_W]    ; sw
    mov r15d, [r12 + VKFB_H]    ; sh
    cmp dword [r12 + VKFB_MSAA4], 0
    je .no_ms
    shl r14d, 1
    shl r15d, 1
.no_ms:
    mov edi, r15d
    call PLT.fermi_adv_tile_mode
    mov [rsp + 188], eax        ; tm
    test r13, r13
    jz .fill_p
    cmp qword [r13 + VKIM_BL_VA], 0
    jne .fill_p
    lea edi, [r14 * 4 + 63]
    and edi, -64
    lea eax, [r15 + 127]
    and eax, -128
    imul rdi, rax
    call PLT.fermi_bl_alloc
    mov [r13 + VKIM_BL_VA], rax
    mov eax, [rsp + 188]
    mov [r13 + VKIM_TILE], eax
.fill_p:
    lea rdi, [rsp + 32]
    xor eax, eax
    mov ecx, SZ_FAP / 8
    rep stosq
    mov eax, [r12 + VKFB_W]
    mov [rsp + 32 + FAP_W], eax
    mov eax, [r12 + VKFB_H]
    mov [rsp + 32 + FAP_H], eax
    mov dword [rsp + 32 + FAP_NRT], 1
    mov eax, [r12 + VKFB_MSAA4]
    mov [rsp + 32 + FAP_MSAA4], eax
    mov eax, [rsp + 188]
    mov [rsp + 32 + FAP_TILE], eax
    mov rax, FERMI_VA_TILED_RT
    test r13, r13
    jz .set_rt
    cmp qword [r13 + VKIM_BL_VA], 0
    je .set_rt
    mov rax, [r13 + VKIM_BL_VA]
.set_rt:
    mov [rsp + 32 + FAP_RTVA], rax
    mov eax, FERMI_RT_FMT_RGBA8
    mov edx, FERMI_RT_FMT_R32F
    cmp dword [r12 + VKFB_SHADOW], 0
    cmovne eax, edx
    mov [rsp + 32 + FAP_RTFMT], eax
    mov rdx, [rsp + 168]
    mov rax, [rdx]
    mov [rsp + 32 + FAP_CLR], rax
    mov rax, [rdx + 8]
    mov [rsp + 32 + FAP_CLR + 8], rax
    mov dword [rsp + 32 + FAP_CMASK], 0x3D
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    lea rdx, [rsp + 32]
    mov rcx, [rsp + 176]
    mov r8d, [rsp + 184]
    xor r9d, r9d
    call PLT.fermi_adv_render
    test eax, eax
    jnz .ret
    test r13, r13
    jz .ret
    cmp dword [r12 + VKFB_SHADOW], 0
    je .chk_det
    cmp dword [r13 + VKIM_HAS_TIC], 0
    jne .ret
    mov qword [rsp + 0], 1
    mov qword [rsp + 8], 1
    mov qword [rsp + 16], 0
    lea rax, [r13 + VKIM_TIC]
    mov [rsp + 24], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov rdx, [r13 + VKIM_BL_VA]
    mov ecx, [r12 + VKFB_W]
    mov r8d, [r12 + VKFB_H]
    mov r9d, [rsp + 188]
    call PLT.fermi_tex_create_rt_view
    test eax, eax
    jnz .ret
    mov dword [r13 + VKIM_HAS_TIC], 1
    jmp .ret
.chk_det:
    cmp dword [r12 + VKFB_MSAA4], 0
    jne .ret
    mov rdx, [r13 + VKIM_VA]
    test rdx, rdx
    jz .ret
    mov ecx, [rsp + 188]
    mov [rsp + 0], rcx
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 32 + FAP_RTVA]
    mov ecx, [r12 + VKFB_W]
    mov r8d, [r12 + VKFB_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
.ret:
    add rsp, 200
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_exec_adv_rp

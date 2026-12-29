pfunc fermi_adv_resolve_msaa4
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 456                ; [rsp]=p(0x88=136B), [144]=d(0x128=296B), [440]=w, [444]=h
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; st
    mov r13, rdx                ; msaa_bl_va
    mov r14, rcx                ; dst_bl_va
    mov [rsp + 440], r8d        ; w
    mov [rsp + 444], r9d        ; h
    cmp [g_rctx], rbx
    je .chk_rt
    mov edi, 1
    mov esi, 49152              ; 2 x fsc_prog_t (vp + fp)
    call PLT.calloc
    test rax, rax
    jz .e1
    mov r15, rax                ; vp = r15, fp = r15 + 24576
    lea rdi, [k_res_vs]
    xor esi, esi                ; FSC_STAGE_VP
    xor edx, edx
    mov rcx, r15
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .fr_e1
    lea rdi, [k_res_fs]
    mov esi, 4                  ; FSC_STAGE_FP
    mov rdx, r15
    lea rcx, [r15 + 24576]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .fr_e1
    mov rdi, rbx
    mov rsi, r15
    mov rdx, [r15 + FSC_BIN_BYTES_OFF]
    lea rcx, [g_rvp]
    call PLT.fermi_load_code
    test eax, eax
    jnz .fr_e1
    mov rdi, rbx
    lea rsi, [r15 + 24576]
    mov rdx, [r15 + 24576 + FSC_BIN_BYTES_OFF]
    lea rcx, [g_rfp]
    call PLT.fermi_load_code
    mov [rsp + 448], rax
    mov rdi, r15
    call PLT.free
    mov rax, [rsp + 448]
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov esi, 256
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [g_rv_va], rax
    mov rdi, rbx
    mov esi, 24
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [g_ri_va], rax
    cmp qword [g_rv_va], 0
    je .e1
    test rax, rax
    jz .e1
    mov rdi, rbx
    mov rsi, [g_rv_va]
    lea rdx, [k_res_qv]
    mov ecx, 256
    call PLT.fermi_write
    mov rdi, rbx
    mov rsi, [g_ri_va]
    lea rdx, [k_res_qi]
    mov ecx, 24
    call PLT.fermi_write
    mov qword [g_rt_va], 0
    mov [g_rctx], rbx
.chk_rt:
    cmp [g_rt_va], r13
    jne .mk_rt
    mov eax, [rsp + 440]
    cmp [g_rt_w], eax
    jne .mk_rt
    mov eax, [rsp + 444]
    cmp [g_rt_h], eax
    je .do_ren
.mk_rt:
    mov edi, [rsp + 444]
    shl edi, 1
    call PLT.fermi_adv_tile_mode
    mov r9d, eax
    sub rsp, 32                 ; args 7..10: r32f=0, sh=0, lin=1, &g_rt_slot
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 1
    lea rax, [g_rt_slot]
    mov [rsp + 24], rax
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r13
    mov ecx, [rsp + 440 + 32]
    shl ecx, 1
    mov r8d, [rsp + 444 + 32]
    shl r8d, 1
    call PLT.fermi_tex_create_rt_view
    add rsp, 32
    test eax, eax
    jnz .e1
    mov [g_rt_va], r13
    mov eax, [rsp + 440]
    mov [g_rt_w], eax
    mov eax, [rsp + 444]
    mov [g_rt_h], eax
.do_ren:
    mov rdi, rsp
    xor eax, eax
    mov ecx, (SZ_ADVP + SZ_ADVD + 8) / 8
    rep stosq
    mov eax, [rsp + 440]
    mov [rsp + OFF_AP_W], eax
    mov eax, [rsp + 444]
    mov [rsp + OFF_AP_H], eax
    mov dword [rsp + OFF_AP_NRT], 1
    mov [rsp + OFF_AP_RTVA], r14
    mov rax, [g_rv_va]
    mov [rsp + 144 + OFF_O_VVA], rax
    mov dword [rsp + 144 + OFF_O_VBY], 256
    mov rax, [g_ri_va]
    mov [rsp + 144 + OFF_O_IVA], rax
    mov dword [rsp + 144 + OFF_O_IBY], 24
    mov dword [rsp + 144 + OFF_O_ICNT], 6
    mov eax, [g_rvp]
    mov [rsp + 144 + OFF_D_VPO], eax
    mov dword [rsp + 144 + OFF_D_VPG], 20
    mov eax, [g_rfp]
    mov [rsp + 144 + OFF_D_FPO], eax
    mov dword [rsp + 144 + OFF_D_FPG], 20
    mov eax, [g_rt_slot]
    mov [rsp + 144 + OFF_D_TEX], eax
    mov dword [rsp + 144 + OFF_D_VSTR], 64
    mov rdi, rbx
    mov rsi, r12
    mov rdx, rsp
    lea rcx, [rsp + 144]
    mov r8d, 1
    xor r9d, r9d
    call fermi_adv_render
    jmp .ret
.fr_e1:
    mov rdi, r15
    call PLT.free
.e1: mov eax, -1
.ret:
    add rsp, 456
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_adv_resolve_msaa4

plfunc vdp_gpa
    xor eax, eax
    cmp esi, 0
    je .f0
    cmp esi, 1
    je .f1
    cmp esi, 2
    je .f2
    cmp esi, 4
    je .f4
    cmp esi, 5
    je .f5
    cmp esi, 10
    je .f10
    cmp esi, 11
    je .f11
    cmp esi, 13
    je .f13
    cmp esi, 14
    je .f14
    cmp esi, 17
    je .f17
    cmp esi, 18
    je .f18
    cmp esi, 20
    je .f20
    cmp esi, 21
    je .f21
    cmp esi, 26
    je .f26
    cmp esi, 35
    je .f35
    cmp esi, 38
    je .f38
    cmp esi, 39
    je .f39
    mov qword [rdx], 0
    mov eax, VDP_BAD_FID
    pret
.f0:  lea rcx, [vdp_getErrStr]
      jmp .st
.f1:  lea rcx, [vdp_gpa]
      jmp .st
.f2:  lea rcx, [vdp_getApiVer]
      jmp .st
.f4:  lea rcx, [vdp_getInfoStr]
      jmp .st
.f5:  lea rcx, [vdp_devDestroy]
      jmp .st
.f10: lea rcx, [vdp_vsCreate]
      jmp .st
.f11: lea rcx, [vdp_vsDestroy]
      jmp .st
.f13: lea rcx, [vdp_vsGet]
      jmp .st
.f14: lea rcx, [vdp_vsPut]
      jmp .st
.f17: lea rcx, [vdp_osCreate]
      jmp .st
.f18: lea rcx, [vdp_osDestroy]
      jmp .st
.f20: lea rcx, [vdp_osGet]
      jmp .st
.f21: lea rcx, [vdp_osPut]
      jmp .st
.f26: lea rcx, [vdp_decCaps]
      jmp .st
.f35: lea rcx, [vdp_vmCreate]
      jmp .st
.f38: lea rcx, [vdp_vmDestroy]
      jmp .st
.f39: lea rcx, [vdp_vmRender]
.st:  mov [rdx], rcx
      pret
pendfunc vdp_gpa

pfunc vdp_imp_device_create_x11
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdx                ; dev*
    mov r13, rcx                ; gpa**
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .hs
    lea rax, [k_def_sock]
.hs: mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .eerr
    mov rbx, rax
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jnz .hd
    lea rax, [k_def_sdir]
.hd: mov r14, rax
    mov rdi, rbx
    mov esi, 2
    call PLT.fermi_boost
    mov edi, 1
    mov esi, SZ_FDEV
    call PLT.calloc
    test rax, rax
    jz .eres
    mov [g_vdp], rax
    mov [rax + FD_GPU], rbx
    mov rdi, rbx
    mov rsi, r14
    lea rdx, [k_knv2rgb]
    lea rcx, [rax + FD_KNV2RGB]
    call vdp_load_k
    test eax, eax
    jnz .efail
    mov rax, [g_vdp]
    mov rdi, rbx
    mov rsi, r14
    lea rdx, [k_kdeint]
    lea rcx, [rax + FD_KDEINT]
    call vdp_load_k
    test eax, eax
    jnz .efail
    mov dword [r12], 1
    lea rax, [vdp_gpa]
    mov [r13], rax
    xor eax, eax
    jmp .ret
.efail:
    mov rdi, [g_vdp]
    call PLT.free
    mov qword [g_vdp], 0
.eerr:
    mov rdi, rbx
    test rdi, rdi
    jz .er
    call PLT.fermi_close
.er: mov eax, VDP_ERR
    jmp .ret
.eres:
    mov rdi, rbx
    call PLT.fermi_close
    mov eax, VDP_RES
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_imp_device_create_x11

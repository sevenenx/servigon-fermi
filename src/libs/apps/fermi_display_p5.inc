; fermi_display_p5.inc - Default human-readable text output & main epilogue

.print_text:
    lea rdi, [k_fmt_t1]
    mov esi, [rsp + 1584]
    shr esi, 16
    movzx edx, byte [rsp + DF_DCB_VER]
    xor eax, eax
    call PLT.printf
    lea rdi, [k_fmt_t2]
    mov esi, [rsp + 1584]
    mov edx, [rsp + 1588]
    mov ecx, [rsp + 1592]
    mov r8d, [rsp + 1596]
    xor eax, eax
    call PLT.printf
    sub rsp, 16
    mov eax, [rsp + 16 + 1620]  ; sor[3]
    mov [rsp], rax
    lea rdi, [k_fmt_t3]
    mov esi, [rsp + 16 + 1600]  ; g0
    mov edx, [rsp + 16 + 1604]  ; g1
    mov ecx, [rsp + 16 + 1608]  ; sor[0]
    mov r8d, [rsp + 16 + 1612]  ; sor[1]
    mov r9d, [rsp + 16 + 1616]  ; sor[2]
    xor eax, eax
    call PLT.printf
    add rsp, 16
    lea rdi, [k_fmt_t4]
    mov esi, [rsp + DF_N_CONNS]
    xor eax, eax
    call PLT.printf
    xor r12d, r12d              ; i = 0
.tc_l:
    cmp r12d, [rsp + DF_N_CONNS]
    jae .tc_done
    imul r13, r12, SZ_FDCB_CONN
    lea r13, [rsp + DF_CONNS + r13]
    movzx edi, byte [r13 + DC_TYPE]
    call PLT.fdcb_conn_type_name
    mov rdx, rax
    movzx eax, byte [r13 + DC_TYPE]
    lea r14, [k_mux_prot]
    cmp eax, 0x40
    je .tc_tag
    test eax, eax
    jz .tc_tag
    lea r14, [k_gf_dir]
.tc_tag:
    sub rsp, 16
    mov [rsp], r14
    lea rdi, [k_fmt_tc]
    movzx esi, byte [r13 + DC_IDX]
    movzx ecx, byte [r13 + DC_TYPE]
    movzx r8d, byte [r13 + DC_HPD]
    movzx r9d, byte [r13 + DC_HPD_GPIO]
    xor eax, eax
    call PLT.printf
    add rsp, 16
    inc r12d
    jmp .tc_l
.tc_done:
    xor r12d, r12d              ; p = 0..2
.tp_l:
    cmp r12d, FDP_MAX_PORTS
    jge .close_ok
    imul r13, r12, SZ_FDP_PORT
    lea r13, [rsp + 592 + r13]
    mov eax, [r13 + DP_SINK_TYPE]
    lea r14, [k_s_dp]
    cmp eax, FDP_SINK_DP
    je .got_kind
    lea r14, [k_s_tmds]
    cmp eax, FDP_SINK_TMDS
    je .got_kind
    lea r14, [k_s_disc]
.got_kind:
    cmp dword [r13 + DP_EDID + ED_VALID], 0
    je .tp_noedid
    sub rsp, 64                 ; 8 stack args
    lea rax, [r13 + DP_EDID + ED_MFG]
    mov [rsp], rax
    lea rax, [r13 + DP_EDID + ED_MODEL]
    mov [rsp + 8], rax
    lea rax, [r13 + DP_EDID + ED_SERIAL]
    mov [rsp + 16], rax
    mov eax, [r13 + DP_EDID + ED_HACTIVE]
    mov [rsp + 24], rax
    mov eax, [r13 + DP_EDID + ED_VACTIVE]
    mov [rsp + 32], rax
    mov eax, [r13 + DP_EDID + ED_REFRESH_HZ]
    mov [rsp + 40], rax
    mov eax, [r13 + DP_EDID + ED_PCLK_KHZ]
    mov [rsp + 48], rax
    lea rax, [k_empty]
    cmp dword [r13 + DP_TRAIN_OK], 0
    je .tp_ntrn
    lea rax, [k_s_trn]
.tp_ntrn:
    mov [rsp + 56], rax
    lea rdi, [k_fmt_dp_ok]
    lea esi, [r12d + 1]
    mov edx, [r13 + DP_SOR_IDX]
    mov ecx, [r13 + DP_AUX_CH]
    movzx r8d, byte [r13 + DP_HPD_GPIO]
    mov r9, r14
    xor eax, eax
    call PLT.printf
    add rsp, 64
    jmp .tp_next
.tp_noedid:
    sub rsp, 16                 ; 2 stack args
    mov eax, [r13 + DP_HPD_HIGH]
    mov [rsp], rax
    mov eax, [r13 + DP_AUX_STAT]
    mov [rsp + 8], rax
    lea rdi, [k_fmt_dp_no]
    lea esi, [r12d + 1]
    mov edx, [r13 + DP_SOR_IDX]
    mov ecx, [r13 + DP_AUX_CH]
    movzx r8d, byte [r13 + DP_HPD_GPIO]
    mov r9, r14
    xor eax, eax
    call PLT.printf
    add rsp, 16
.tp_next:
    inc r12d
    jmp .tp_l
.close_ok:
    mov rdi, rbx
    call PLT.fermi_close
    xor eax, eax
.ret:
    add rsp, 1688
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc main

pic_noexec_stack

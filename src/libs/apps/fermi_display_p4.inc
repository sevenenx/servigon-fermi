; fermi_display_p4.inc - SOR reads, AUX probe, EVO/JSON/Text output

    xor r12d, r12d              ; s = 0..3
.sor_l:
    cmp r12d, 4
    jge .sor_done
    mov esi, r12d
    shl esi, 11
    add esi, 0x61C004
    mov rdi, rbx
    lea rdx, [rsp + 1608 + r12*4]
    call PLT.fermi_disp_rd32
    inc r12d
    jmp .sor_l
.sor_done:
    lea rdi, [rsp + 592]        ; ports[3]
    xor esi, esi
    mov edx, FDP_MAX_PORTS * SZ_FDP_PORT
    call PLT.memset
    cmp dword [rsp + 1644], 0
    je .aux_done
    xor r12d, r12d              ; p = 0..2
.aux_l:
    cmp r12d, FDP_MAX_PORTS
    jge .aux_done
    imul r13, r12, SZ_FDP_PORT
    lea r13, [rsp + 592 + r13]
    mov rdi, rbx
    mov esi, r12d
    mov rdx, r13
    call PLT.fdp_probe_port
    cmp dword [rsp + 1652], 0
    je .aux_next
    cmp dword [r13 + DP_SINK_TYPE], FDP_SINK_DP
    jne .aux_next
    mov edx, 154000
    cmp dword [r13 + DP_EDID + ED_VALID], 0
    je .do_trn
    mov edx, [r13 + DP_EDID + ED_PCLK_KHZ]
.do_trn:
    mov rdi, rbx
    mov rsi, r13
    call PLT.fdp_train_link
.aux_next:
    inc r12d
    jmp .aux_l
.aux_done:
    cmp dword [rsp + 1648], 0
    je .chk_json
    ; --evo-test
    mov r12d, -1                ; sink = -1
    xor ecx, ecx
.find_sink:
    cmp ecx, FDP_MAX_PORTS
    jge .got_sink
    imul rdx, rcx, SZ_FDP_PORT
    cmp dword [rsp + 592 + rdx + DP_EDID + ED_VALID], 0
    je .fs_next
    mov r12d, ecx
    jmp .got_sink
.fs_next:
    inc ecx
    jmp .find_sink
.got_sink:
    lea rsi, [rsp + 1408]       ; &mode
    test r12d, r12d
    js .evo_no_edid
    imul rdx, r12, SZ_FDP_PORT
    lea rdi, [rsp + 592 + rdx + DP_EDID]
    call PLT.fevo_mode_from_edid
    jmp .evo_run
.evo_no_edid:
    mov rdi, rsi
    cmp dword [rsp + 1660], 0
    je .evo_720
    call PLT.fevo_mode_1080p
    jmp .evo_run
.evo_720:
    call PLT.fevo_mode_720p
.evo_run:
    mov edx, 1                  ; sor_idx
    xor ecx, ecx                ; sink_conn
    test r12d, r12d
    js .evo_call
    lea edx, [r12d + 1]
    mov ecx, 1
.evo_call:
    mov rdi, rbx
    lea rsi, [rsp + 1408]       ; &mode
    lea r8, [rsp + 1456]        ; &er
    call PLT.fevo_run_scanout_test
    test eax, eax
    jz .evo_ok
    mov r12d, eax
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_evo]
    mov edx, r12d
    xor eax, eax
    call PLT.fprintf
    mov rdi, rbx
    call PLT.fermi_close
    mov eax, 3
    jmp .ret
.evo_ok:
    sub rsp, 80                 ; 10 stack args
    mov eax, [rsp + 80 + 1456 + ER_BASE_PB_DW]
    mov [rsp], rax
    mov eax, [rsp + 80 + 1456 + ER_CURS_BEFORE]
    mov [rsp + 8], rax
    mov eax, [rsp + 80 + 1456 + ER_CURS_ACTIVE]
    mov [rsp + 16], rax
    mov eax, [rsp + 80 + 1456 + ER_CURS_AFTER]
    mov [rsp + 24], rax
    mov eax, [rsp + 80 + 1456 + ER_HEAD0_RG_CTRL]
    mov [rsp + 32], rax
    mov eax, [rsp + 80 + 1456 + ER_HEAD0_RG_SIZE]
    mov [rsp + 40], rax
    mov eax, [rsp + 80 + 1456 + ER_HEAD0_HLINE]
    mov [rsp + 48], rax
    mov eax, [rsp + 80 + 1456 + ER_HEAD0_VLINE]
    mov [rsp + 56], rax
    mov eax, [rsp + 80 + 1456 + ER_FLIPS_OK]
    mov [rsp + 64], rax
    mov eax, [rsp + 80 + 1456 + ER_SINK_CONN]
    mov [rsp + 72], rax
    lea rdi, [k_fmt_evo]
    mov esi, [rsp + 80 + 1456 + ER_EVO_CLASS]
    mov edx, [rsp + 80 + 1456 + ER_MODE + EM_HACTIVE]
    mov ecx, [rsp + 80 + 1456 + ER_MODE + EM_VACTIVE]
    mov r8d, [rsp + 80 + 1456 + ER_MODE + EM_PCLK_KHZ]
    mov r9d, [rsp + 80 + 1456 + ER_CORE_PB_DW]
    xor eax, eax
    call PLT.printf
    add rsp, 80
    jmp .close_ok
.chk_json:
    cmp dword [rsp + 1640], 0
    je .print_text
    mov rdi, rsp
    lea rsi, [rsp + 1584]
    lea rdx, [rsp + 592]
    call disp_print_json
    jmp .close_ok

include 'fermi_display_p5.inc'

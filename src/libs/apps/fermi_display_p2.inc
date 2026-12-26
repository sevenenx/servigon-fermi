; fermi_display_p2.inc - disp_print_json & disp_watch_hpd

; static void disp_print_json(dcb, regs[10], ports[3])
plfunc disp_print_json
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; dcb
    mov r12, rsi                ; regs[10]
    mov r13, rdx                ; ports[3]
    ; Header
    sub rsp, 64
    mov eax, [r12 + 16]         ; g0
    mov [rsp], rax
    mov eax, [r12 + 20]         ; g1
    mov [rsp + 8], rax
    mov eax, [r12 + 24]         ; sor[0]
    mov [rsp + 16], rax
    mov eax, [r12 + 28]         ; sor[1]
    mov [rsp + 24], rax
    mov eax, [r12 + 32]         ; sor[2]
    mov [rsp + 32], rax
    mov eax, [r12 + 36]         ; sor[3]
    mov [rsp + 40], rax
    movzx eax, byte [rbx + DF_DCB_VER]
    mov [rsp + 48], rax
    lea rdi, [k_fmt_j_hdr]
    mov esi, [r12]              ; cap
    mov edx, esi
    shr edx, 16
    mov ecx, [r12 + 4]          ; ch0
    mov r8d, [r12 + 8]          ; ch1
    mov r9d, [r12 + 12]         ; ch2
    xor eax, eax
    call PLT.printf
    add rsp, 64
    ; Connectors
    xor r14d, r14d
.c_l:
    cmp r14d, [rbx + DF_N_CONNS]
    jae .c_done
    imul r15, r14, SZ_FDCB_CONN
    lea r15, [rbx + DF_CONNS + r15]
    movzx edi, byte [r15 + DC_TYPE]
    call PLT.fdcb_conn_type_name
    mov rcx, rax
    sub rsp, 16
    movzx eax, byte [r15 + DC_HPD_GPIO]
    mov [rsp], rax
    lea rdi, [k_fmt_j_conn]
    lea rsi, [k_empty]
    test r14d, r14d
    jz .c_nc
    lea rsi, [k_comma]
.c_nc:
    movzx edx, byte [r15 + DC_IDX]
    movzx r8d, byte [r15 + DC_TYPE]
    movzx r9d, byte [r15 + DC_HPD]
    xor eax, eax
    call PLT.printf
    add rsp, 16
    inc r14d
    jmp .c_l
.c_done:
    lea rdi, [k_fmt_j_m1]
    xor eax, eax
    call PLT.printf
    ; Outputs
    xor r14d, r14d
.o_l:
    cmp r14d, [rbx + DF_N_OUTS]
    jae .o_done
    mov r15, r14
    shl r15, 4
    lea r15, [rbx + DF_OUTS + r15]
    movzx edi, byte [r15 + DO_TYPE]
    call PLT.fdcb_out_type_name
    mov rcx, rax
    sub rsp, 16
    movzx eax, byte [r15 + DO_ORS]
    mov [rsp], rax
    lea rdi, [k_fmt_j_out]
    lea rsi, [k_empty]
    test r14d, r14d
    jz .o_nc
    lea rsi, [k_comma]
.o_nc:
    movzx edx, byte [r15 + DO_IDX]
    movzx r8d, byte [r15 + DO_CONN_IDX]
    movzx r9d, byte [r15 + DO_I2C_IDX]
    xor eax, eax
    call PLT.printf
    add rsp, 16
    inc r14d
    jmp .o_l
.o_done:
    lea rdi, [k_fmt_j_m2]
    xor eax, eax
    call PLT.printf
    ; DP-AUX ports
    xor r14d, r14d
.p_l:
    cmp r14d, FDP_MAX_PORTS
    jge .p_done
    imul r15, r14, SZ_FDP_PORT
    add r15, r13
    sub rsp, 64
    mov eax, [r15 + DP_EDID + ED_VALID]
    mov [rsp], rax
    lea rcx, [k_empty]
    test eax, eax
    jz .p_nmfg
    lea rcx, [r15 + DP_EDID + ED_MFG]
.p_nmfg:
    mov [rsp + 8], rcx
    lea rcx, [r15 + DP_EDID + ED_MODEL]
    mov [rsp + 16], rcx
    lea rcx, [r15 + DP_EDID + ED_SERIAL]
    mov [rsp + 24], rcx
    mov eax, [r15 + DP_EDID + ED_HACTIVE]
    mov [rsp + 32], rax
    mov eax, [r15 + DP_EDID + ED_VACTIVE]
    mov [rsp + 40], rax
    mov eax, [r15 + DP_EDID + ED_REFRESH_HZ]
    mov [rsp + 48], rax
    lea rdi, [k_fmt_j_dp]
    lea rsi, [k_empty]
    test r14d, r14d
    jz .p_nc
    lea rsi, [k_comma]
.p_nc:
    mov edx, r14d
    mov ecx, [r15 + DP_HPD_HIGH]
    mov r8d, [r15 + DP_SINK_TYPE]
    mov r9d, [r15 + DP_AUX_STAT]
    xor eax, eax
    call PLT.printf
    add rsp, 64
    inc r14d
    jmp .p_l
.p_done:
    lea rdi, [k_fmt_j_end]
    xor eax, eax
    call PLT.printf
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc disp_print_json

include 'fermi_display_p2b.inc'

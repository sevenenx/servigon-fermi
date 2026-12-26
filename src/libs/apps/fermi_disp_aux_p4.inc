; fermi_disp_aux_p4.inc - fdp_probe_port implementation

; int fdp_probe_port(gpu, port_idx, *out)
; Locals (5 callee=40B, sub rsp, 24 -> 64B aligned):
;  [rsp+0]=z(1B), [rsp+4]=st(4B), [rsp+8]=ok(4B)
pfunc fdp_probe_port
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    test rdi, rdi
    jz .err1
    test rdx, rdx
    jz .err1
    test esi, esi
    js .err1
    cmp esi, FDP_MAX_PORTS
    jge .err1
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; port_idx
    mov r13, rdx                ; out
    mov rdi, r13
    xor esi, esi
    mov edx, SZ_FDP_PORT
    call PLT.memset
    mov [r13 + DP_PORT_IDX], r12d
    lea eax, [r12d + 1]
    mov [r13 + DP_SOR_IDX], eax
    mov [r13 + DP_AUX_CH], r12d
    lea rax, [k_i2c_reg]
    mov eax, [rax + r12*4]
    mov [r13 + DP_I2C_REG], eax
    lea rax, [k_hpd_gpio]
    movzx eax, byte [rax + r12]
    mov [r13 + DP_HPD_GPIO], al
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    lea rcx, [r13 + DP_AUX_STAT]
    call fdp_read_hpd
    mov [r13 + DP_HPD_HIGH], eax
    ; Try DPCD read via AUX (cmd=9, addr=0, len=16)
    sub rsp, 16
    lea rax, [r13 + DP_AUX_STAT]
    mov [rsp], rax
    mov rdi, rbx
    mov esi, [r13 + DP_AUX_CH]
    mov edx, 9
    xor ecx, ecx
    lea r8, [r13 + DP_DPCD]
    mov r9d, 16
    call fdp_aux_xfer
    add rsp, 16
    test eax, eax
    jnz .try_tmds
    cmp byte [r13 + DP_DPCD], 0x10
    jb .try_tmds
    mov dword [r13 + DP_SINK_TYPE], FDP_SINK_DP
    mov byte [rsp], 0           ; z = 0
    mov dword [rsp + 4], 0      ; st = 0
    sub rsp, 16
    lea rax, [rsp + 20]         ; &st
    mov [rsp], rax
    mov rdi, rbx
    mov esi, [r13 + DP_AUX_CH]
    mov edx, 4
    mov ecx, 0x50
    lea r8, [rsp + 16]          ; &z
    mov r9d, 1
    call fdp_aux_xfer
    add rsp, 16
    test eax, eax
    jnz .ret_ok
    mov r14d, 1                 ; ok = 1
    xor r15d, r15d              ; b = 0..7
.edid_l:
    cmp r15d, 8
    jae .edid_done
    test r14d, r14d
    jz .edid_done
    mov edx, 1
    cmp r15d, 7
    jae .edid_cmd
    mov edx, 5
.edid_cmd:
    mov eax, r15d
    shl eax, 4
    lea r8, [r13 + DP_EDID_RAW + rax]
    sub rsp, 16
    lea rax, [rsp + 20]         ; &st
    mov [rsp], rax
    mov rdi, rbx
    mov esi, [r13 + DP_AUX_CH]
    mov ecx, 0x50
    mov r9d, 16
    call fdp_aux_xfer
    add rsp, 16
    xor r14d, r14d
    test eax, eax
    jnz .edid_next
    mov r14d, 1
.edid_next:
    inc r15d
    jmp .edid_l
.edid_done:
    test r14d, r14d
    jz .ret_ok
    lea rdi, [r13 + DP_EDID_RAW]
    lea rsi, [r13 + DP_EDID]
    call PLT.fedid_decode
    jmp .ret_ok
.try_tmds:
    mov rdi, rbx
    mov esi, [r13 + DP_AUX_CH]
    mov edx, [r13 + DP_I2C_REG]
    lea rcx, [r13 + DP_EDID_RAW]
    call fdp_i2c_read_edid
    test eax, eax
    jnz .ret_ok
    lea rdi, [r13 + DP_EDID_RAW]
    lea rsi, [r13 + DP_EDID]
    call PLT.fedid_decode
    test eax, eax
    jnz .ret_ok
    mov dword [r13 + DP_SINK_TYPE], FDP_SINK_TMDS
.ret_ok:
    xor eax, eax
    jmp .ret
.err1:
    mov eax, -1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_probe_port

pic_noexec_stack

; =============================================================================
; fermi_bridge_probe.asm - Pure FASM2 Ring-0 EDID Validator & DP/TMDS Port Probe
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn fermi_dp_aux_xfer
extrn fermi_dp_i2c_edid
extrn __udelay
extrn mutex_lock
extrn mutex_unlock

section '.rodata' align 8
klobj k_edid_sig
    db 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00
kendobj k_edid_sig

section '.text' executable align 16

; static int edid_ok(const u8 e[128])
klfunc edid_ok
    mov rax, [rdi]
    lea rcx, [k_edid_sig]
    cmp rax, [rcx]
    jne .bad
    xor eax, eax
    xor ecx, ecx
.sum:
    add al, [rdi + rcx]
    inc ecx
    cmp ecx, 128
    jb .sum
    test al, al
    jnz .bad
    mov eax, 1
    kret
.bad:
    xor eax, eax
    kret
kendfunc edid_ok

; int fermi_dp_probe_port(struct fermi_dev *fdev, struct fermi_dp_port *p)
kfunc fermi_dp_probe_port
    push rbx
    push r12
    push r13
    sub rsp, 16
    mov rbx, rdi                ; fdev
    mov r12, rsi                ; p
    mov dword [r12 + DP_SINK_TYPE], FERMI_SINK_NONE
    mov dword [r12 + DP_EDID_VALID], 0
    test rbx, rbx
    jz .ret_zero
    cmp qword [rbx + FDEV_BAR0], 0
    je .ret_zero
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    ; Wake waking DP sink out of D3 standby (returns -ENXIO immediately if HPD=0)
    mov byte [rsp], 1
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x600
    mov r8, rsp
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jnz .rd_dpcd
    mov edi, 1000
    call PLT.__udelay
.rd_dpcd:
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 9
    xor ecx, ecx
    lea r8, [r12 + DP_DPCD]
    mov r9d, 16
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jnz .try_i2c
    cmp byte [r12 + DP_DPCD], 0x10
    jb .try_i2c
    mov dword [r12 + DP_SINK_TYPE], FERMI_SINK_DP
    mov byte [rsp], 0
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 4
    mov ecx, 0x50
    mov r8, rsp
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jnz .unlock
    xor r13d, r13d              ; b = 0..7
.edid_blk:
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 5
    mov eax, 1
    cmp r13d, 7
    cmove edx, eax
    mov ecx, 0x50
    mov eax, r13d
    shl eax, 4
    lea r8, [r12 + DP_EDID + rax]
    mov r9d, 16
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jnz .unlock
    inc r13d
    cmp r13d, 8
    jb .edid_blk
    lea rdi, [r12 + DP_EDID]
    call edid_ok
    test eax, eax
    jz .unlock
    mov dword [r12 + DP_EDID_VALID], 1
    jmp .unlock
.try_i2c:
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, [r12 + DP_I2C_REG]
    lea rcx, [r12 + DP_EDID]
    call PLT.fermi_dp_i2c_edid
    test eax, eax
    jnz .unlock
    lea rdi, [r12 + DP_EDID]
    call edid_ok
    test eax, eax
    jz .unlock
    mov dword [r12 + DP_SINK_TYPE], FERMI_SINK_TMDS
    mov dword [r12 + DP_EDID_VALID], 1
.unlock:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    cmp dword [r12 + DP_SINK_TYPE], FERMI_SINK_NONE
    setne al
    jmp .done
.ret_zero:
    xor eax, eax
.done:
    add rsp, 16
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dp_probe_port

kmod_noexec_stack

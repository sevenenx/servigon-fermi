; =============================================================================
; fermi_bridge_aux.asm - Pure FASM2 Ring-0 HPD GPIO, DP-AUX & Pad Mode Control
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __udelay

section '.rodata' align 8
klobj k_hpd_gpio
    db 1, 19, 15, 0
kendobj k_hpd_gpio
klobj k_i2c_reg
    dd 0x00E764, 0x00E780, 0x00E79C
kendobj k_i2c_reg
klobj k_gpio_regs
    dd 0x00E104, 0x00E108, 0x00E280, 0x00E284
kendobj k_gpio_regs

section '.text' executable align 16

; void fermi_dp_pad_mode(struct fermi_dev *d, u8 ch, int to_i2c)
kfunc fermi_dp_pad_mode
    mov rax, [rdi + FDEV_BAR0]
    movzx ecx, sil
    imul ecx, ecx, 0x50
    mov r8d, [rax + rcx + 0xE500]
    and r8d, not 0x0000C003
    mov r9d, 0x00000002
    mov r10d, 0x0000C001
    test edx, edx
    cmovnz r9d, r10d
    or r8d, r9d
    mov [rax + rcx + 0xE500], r8d
    and dword [rax + rcx + 0xE50C], not 1
    kret
kendfunc fermi_dp_pad_mode

; void fermi_dp_init_port(struct fermi_dp_port *p, int idx)
kfunc fermi_dp_init_port
    push rdi
    xor eax, eax
    mov ecx, SZ_DP_PORT / 8
    rep stosq
    pop rdi
    mov [rdi + DP_PORT_IDX], sil
    lea eax, [rsi + 1]
    mov [rdi + DP_SOR_IDX], al  ; SOR1..3 (NEVER SOR0 LVDS!)
    mov [rdi + DP_AUX_CH], sil
    movsxd rdx, esi
    lea rcx, [k_hpd_gpio]
    mov al, [rcx + rdx]
    mov [rdi + DP_HPD_GPIO], al
    lea rcx, [k_i2c_reg]
    mov eax, [rcx + rdx*4]
    mov [rdi + DP_I2C_REG], eax
    kret
kendfunc fermi_dp_init_port

; u32 fermi_dp_hpd_mask(struct fermi_dev *fdev)
kfunc fermi_dp_hpd_mask
    xor eax, eax
    test rdi, rdi
    jz .done
    mov rdx, [rdi + FDEV_BAR0]
    test rdx, rdx
    jz .done
    lea r8, [k_hpd_gpio]
    lea r9, [k_gpio_regs]
    xor ecx, ecx                ; i = 0..2
.loop:
    movzx esi, byte [r8 + rcx]  ; ln
    mov r10d, esi
    shr r10d, 3
    mov r10d, [r9 + r10*4]      ; gr[ln >> 3]
    mov r10d, [rdx + r10]       ; gv
    and esi, 7
    shl esi, 2
    mov r11d, 4
    push rcx
    mov cl, sil
    shl r11d, cl
    pop rcx
    test r10d, r11d
    jnz .set_bit
    imul esi, ecx, 0x50
    test dword [rdx + rsi + 0xE4E8], 0x10000000
    jz .next
.set_bit:
    bts eax, ecx
.next:
    inc ecx
    cmp ecx, FERMI_DP_PORTS
    jb .loop
.done:
    kret
kendfunc fermi_dp_hpd_mask

; int fermi_dp_aux_xfer(d, ch, type, addr, buf, len)
; Saved regs: [rbp-8..-40] (rbx,r12,r13,r14,r15 = 40B); sub rsp, 56 -> frame 96B
; Locals: [rbp-56..-41]=x[4](16B), [rbp-64]=len, [rbp-72]=buf, [rbp-80]=ctrl
kfunc fermi_dp_aux_xfer
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    mov rbx, rdi                ; d
    movzx r12d, sil             ; ch
    movzx r13d, dl              ; type
    mov r14d, ecx               ; addr
    mov [rbp - 72], r8          ; buf
    movzx eax, r9b
    cmp eax, 16
    mov ecx, 16
    cmova eax, ecx
    mov [rbp - 64], eax         ; len (clamped <= 16)
    imul r15d, r12d, 0x50       ; b = ch * 0x50
    xor edx, edx
    mov esi, r12d
    call fermi_dp_pad_mode
    mov r12, [rbx + FDEV_BAR0]
    mov eax, [r12 + r15 + 0xE4E4]
    and eax, not 0x00300000
    or eax, 0x00100000
    mov [r12 + r15 + 0xE4E4], eax
    mov ecx, 500
.wait_rdy:
    mov eax, [r12 + r15 + 0xE4E4]
    and eax, 0x03000000
    cmp eax, 0x01000000
    je .rdy_ok
    push rcx
    mov edi, 2
    call PLT.__udelay
    pop rcx
    dec ecx
    jnz .wait_rdy
.rdy_ok:
    mov eax, [r12 + r15 + 0xE4E8]
    mov [r12 + r15 + 0xE4E8], eax
    test eax, 0x10000000
    jnz .hpd_ok
    and dword [r12 + r15 + 0xE4E4], not 0x00310000
    mov eax, -ENXIO
    jmp .out
.hpd_ok:
    mov qword [rbp - 56], 0
    mov qword [rbp - 48], 0
    test r13d, 1
    jnz .build_ctrl
    mov rsi, [rbp - 72]
    test rsi, rsi
    jz .build_ctrl
    mov ecx, [rbp - 64]
    test ecx, ecx
    jz .build_ctrl
    lea rdi, [rbp - 56]
    rep movsb
    mov eax, [rbp - 56]
    mov [r12 + r15 + 0xE4C0], eax
    mov eax, [rbp - 52]
    mov [r12 + r15 + 0xE4C4], eax
    mov eax, [rbp - 48]
    mov [r12 + r15 + 0xE4C8], eax
    mov eax, [rbp - 44]
    mov [r12 + r15 + 0xE4CC], eax
.build_ctrl:
    mov eax, [r12 + r15 + 0xE4E4]
    and eax, not 0x0001F1FF
    mov edx, r13d
    shl edx, 12
    or eax, edx
    mov ecx, [rbp - 64]
    test ecx, ecx
    jz .len_zero
    dec ecx
    jmp .len_set
.len_zero:
    mov ecx, 0x100

include 'fermi_bridge_aux_p2.inc'

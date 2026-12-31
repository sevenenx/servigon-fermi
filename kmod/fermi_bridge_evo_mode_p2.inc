.chk_sv3:
    test dword [rbp - 60], 0x40
    jz .ack_sv
    mov r8, [rbp - 48]
    test r8, r8
    jz .sv3_off
    mov rdi, rbx
    movzx esi, byte [r8 + DP_SOR_IDX]
    mov edx, 1
    call PLT.fermi_dp_sor_power
    jmp .ack_sv
.sv3_off:
    movzx esi, byte [rbp + 16]  ; off_sor
    cmp esi, 1
    jb .ack_sv
    cmp esi, 3
    ja .ack_sv
    mov rdi, rbx
    xor edx, edx
    call PLT.fermi_dp_sor_power
.ack_sv:
    mov dword [r14 + 0x610030], 0x80000000
    test dword [rbp - 60], 0x40
    jnz .sv_done
    jmp .sv_sleep
.no_sv:
    test r13d, r13d
    jnz .sv_sleep
    cmp r15d, 20
    jbe .sv_sleep
    mov eax, [rbx + FDEV_EVO_PUT]
    shl eax, 2
    cmp [r14 + 0x640004], eax
    je .sv_done
.sv_sleep:
    mov edi, 200
    mov esi, 400
    mov edx, K_TASK_UNINT
    call PLT.usleep_range_state
    inc r15d
    cmp r15d, 2500
    jb .sv_loop
.sv_done:
    mov dword [rbx + FDEV_MODESET_BUSY], 0
    cmp dword [rbx + FDEV_VBL_MASK], 0
    je .sv_out
    mov dword [r14 + 0x610024], 0x0000000C
    or dword [r14 + 0x000640], 0x04000000
    mov byte [r14 + 0x088068], 0xFF
.sv_out:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc evo_push_kick

; int fermi_evo_modeset(d, head, p, m, pitch)
kfunc fermi_evo_modeset
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136                ; pb[32]=128B + 8B align (5*8+136=176)
    test rdi, rdi
    jz .einval
    cmp dword [rdi + FDEV_EVO_RDY], 0
    je .einval
    movzx r12d, sil
    cmp r12d, FERMI_HEADS
    jae .einval
    movzx eax, byte [rdx + DP_SOR_IDX]
    cmp eax, 1
    jb .einval
    cmp eax, 3
    ja .einval
    mov rbx, rdi                ; d
    mov r13, rdx                ; p
    mov r14, rcx                ; m
    mov r15d, r8d               ; pitch
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    add r15d, 255
    and r15d, -256
    mov [rbx + FDEV_HEAD_PITCH + r12*4], r15d
    mov dword [rbx + FDEV_SH_H + r12*4], 0
    mov dword [rbx + FDEV_FB_BACK + r12*4], 1 ; modeset shows FB_A, next upload writes FB_B!
    lea rdi, [rbx + FDEV_FB_PDIRTY]
    mov eax, r12d
    shl eax, 8
    add rdi, rax
    xor eax, eax
    mov ecx, 32
    rep stosq
    mov edx, r12d
    shl edx, 10                 ; ho = head * 0x400
    mov rdi, rsp                ; pb
    lea eax, [rdx + 0x0804 + (2 shl 18)]
    mov [rdi], eax
    mov eax, [r14 + EM_PCLK_KHZ]
    and eax, 0x3FFFFF
    or eax, (2 shl 22)
    mov [rdi + 4], eax
    mov dword [rdi + 8], 0
    lea eax, [rdx + 0x0810 + (8 shl 18)]
    mov [rdi + 12], eax
    mov dword [rdi + 16], 0
    mov eax, [r14 + EM_VTOTAL]
    shl eax, 16
    or eax, [r14 + EM_HTOTAL]
    mov [rdi + 20], eax
    mov eax, [r14 + EM_VSYNC_END]
    shl eax, 16
    or eax, [r14 + EM_HSYNC_END]
    mov [rdi + 24], eax
    mov eax, [r14 + EM_VBLK_END]
    shl eax, 16
    or eax, [r14 + EM_HBLK_END]
    mov [rdi + 28], eax
    mov eax, [r14 + EM_VBLK_START]
    shl eax, 16
    or eax, [r14 + EM_HBLK_START]
    mov [rdi + 32], eax
    mov dword [rdi + 36], 1
    mov eax, [r14 + EM_BLANKUS]
    and eax, 0xFFF
    mov [rdi + 40], eax
    mov dword [rdi + 44], 0
    lea eax, [rdx + 0x0860 + (1 shl 18)]
    mov [rdi + 48], eax
    mov eax, (FERMI_DISP_VRAM_BASE + FERMI_DISP_FB0_OFF) shr 8
    mov ecx, (FERMI_DISP_VRAM_BASE + FERMI_DISP_FB1_OFF) shr 8
    test r12d, r12d
    cmovnz eax, ecx
    mov [rdi + 52], eax
    lea eax, [rdx + 0x0868 + (4 shl 18)]
    mov [rdi + 56], eax
    mov ecx, [r14 + EM_VACTIVE]
    shl ecx, 16
    or ecx, [r14 + EM_HACTIVE]
    mov [rdi + 60], ecx
    mov eax, r15d
    and eax, 0x3FF00
    or eax, 0x00100000
    mov [rdi + 64], eax
    mov dword [rdi + 68], 0xCF00
    mov dword [rdi + 72], EVO_DMA_HANDLE
    lea eax, [rdx + 0x08C0 + (1 shl 18)]
    mov [rdi + 76], eax
    mov dword [rdi + 80], 0
    lea eax, [rdx + 0x08C8 + (1 shl 18)]
    mov [rdi + 84], eax
    mov [rdi + 88], ecx
    lea eax, [rdx + 0x08D8 + (2 shl 18)]
    mov [rdi + 92], eax
    mov [rdi + 96], ecx
    mov [rdi + 100], ecx
    movzx eax, byte [r13 + DP_SOR_IDX]
    shl eax, 6
    add eax, 0x0600 + (1 shl 18)
    mov [rdi + 104], eax
    mov eax, 1
    mov ecx, r12d
    shl eax, cl
    mov ecx, 0x100
    cmp dword [r13 + DP_SINK_TYPE], FERMI_SINK_DP
    mov edx, 0x800
    cmove ecx, edx
    or eax, ecx
    movzx edx, byte [r14 + EM_NHSYNC]
    shl edx, 12
    or eax, edx
    movzx edx, byte [r14 + EM_NVSYNC]
    shl edx, 13
    or eax, edx
    or eax, (5 shl 16)
    mov [rdi + 108], eax
    mov dword [rdi + 112], (1 shl 18) or 0x0080
    mov dword [rdi + 116], 0
    sub rsp, 16                 ; 7th arg off_sor=0
    mov qword [rsp], 0
    lea rsi, [rsp + 16]         ; pb
    mov rdi, rbx
    mov edx, 30
    mov ecx, r12d
    mov r8, r13
    mov r9, r14
    call evo_push_kick
    add rsp, 16
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL

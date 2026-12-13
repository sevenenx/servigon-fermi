; =============================================================================
; fermi_daemon_disp.inc - Allowlisted PDISP / PMGR I2C / DP-AUX Ring-3 Ops
; Strictly forbids touching LVDS SOR0 (0x61C000..0x61C7FF) or non-display regs!
; =============================================================================

; _disp_rd_allowed(edi=reg) -> eax (1=ok, 0=deny)
_disp_rd_allowed:
    test edi, 3
    jnz .no
    cmp edi, 0x00E000
    jb .no
    cmp edi, 0x00EFFC
    jbe .yes
    cmp edi, 0x610000
    jb .no
    cmp edi, 0x61FFFC
    jbe .yes
    cmp edi, 0x640000
    jb .no
    cmp edi, 0x64FFFC
    jbe .yes
.no:
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

; _disp_wr_allowed(edi=reg) -> eax (1=ok, 0=deny)
; Blocks SOR0 (LVDS muxed with i915) and DAC0/1 (VGA muxed with i915)!
_disp_wr_allowed:
    test edi, 3
    jnz .no
    cmp edi, 0x00E138
    jb .no
    cmp edi, 0x00E194
    jbe .yes
    cmp edi, 0x00E4C0
    jb .no
    cmp edi, 0x00E5FC
    jbe .yes
    cmp edi, 0x00E764                        ; NV50 I2C ports 6..9 (dock DVI/DP++)
    jb .no
    cmp edi, 0x00E7BC
    jbe .yes
    cmp edi, 0x00E800                        ; SPPLL0/1 & DP spread-spectrum
    jb .no
    cmp edi, 0x00EAFC
    jbe .yes
    cmp edi, 0x610000
    jb .no
    cmp edi, 0x619FFC                        ; PDISP core/heads/ctrl (pre-DAC/SOR0)
    jbe .yes
    cmp edi, 0x61C800                        ; Skip DAC (0x61A000..0x61BFFF) & SOR0 LVDS!
    jb .no
    cmp edi, 0x61FFFC                        ; SOR1..3 (Mini-DP / HDMI / Dock-DP)
    jbe .yes
    cmp edi, 0x640000
    jb .no
    cmp edi, 0x64FFFC                        ; PDISP EVO USER pushbuffer doors
    jbe .yes
.no:
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

; fd_op_disp_rd() - a0=reg -> aux=val32
fd_op_disp_rd:
    push rbx
    mov ebx, dword [ipc_req + FREQ_A0]
    mov edi, ebx
    call _disp_rd_allowed
    test eax, eax
    jz .deny
    lea rdi, [hal_ctx]
    mov esi, ebx
    call hal_mmio_rd32
    mov ebx, eax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], ebx
    pop rbx
    ret
.deny:
    lea rdi, [ipc_rep]
    mov esi, -13                             ; -EACCES
    call fd_fill_rep_hdr
    pop rbx
    ret

; fd_op_disp_wr() - a0=reg, a1=val32
fd_op_disp_wr:
    push rbx
    push r12
    mov ebx, dword [ipc_req + FREQ_A0]
    mov r12d, dword [ipc_req + FREQ_A1]
    mov edi, ebx
    call _disp_wr_allowed
    test eax, eax
    jz .deny
    lea rdi, [hal_ctx]
    mov esi, ebx
    mov edx, r12d
    call hal_mmio_wr32
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop r12
    pop rbx
    ret
.deny:
    lea rdi, [ipc_rep]
    mov esi, -13
    call fd_fill_rep_hdr
    pop r12
    pop rbx
    ret

; fd_op_disp_aux() - a0=ch(0..3), a1=cmd(9=AUX_RD,1=I2C_RD), a2=addr, a3=len(1..16)
; Returns aux=AUX_STAT, q0/q1=16B DATA_IN
fd_op_disp_aux:
    push rbx
    push r12
    push r13
    push r14
    mov eax, dword [ipc_req + FREQ_A0]
    cmp eax, 3
    ja .bad
    imul ebx, eax, 0x50
    add ebx, 0x00E4C0                        ; AUX base: +0x20=ADDR, +0x24=CTRL, +0x28=STAT
    mov r12d, dword [ipc_req + FREQ_A1]      ; cmd
    mov r13d, dword [ipc_req + FREQ_A2]      ; addr
    mov r14d, dword [ipc_req + FREQ_A3]      ; len (1..16)
    test r14d, r14d
    jz .bad
    cmp r14d, 16
    ja .bad
    ; Write AUX_ADDR
    lea rdi, [hal_ctx]
    lea esi, [ebx + 0x20]
    mov edx, r13d
    and edx, 0xFFFFF
    call hal_mmio_wr32
    ; Trigger AUX_CTRL = (cmd<<12) | ((len-1)&0xF) | (1<<16)
    mov edx, r12d
    shl edx, 12
    lea eax, [r14d - 1]
    and eax, 0xF
    or edx, eax
    or edx, 0x00010000
    lea rdi, [hal_ctx]
    lea esi, [ebx + 0x24]
    call hal_mmio_wr32
    ; Poll completion (bit 16 clear)
    mov ecx, 4000
.wait:
    push rcx
    lea rdi, [hal_ctx]
    lea esi, [ebx + 0x24]
    call hal_mmio_rd32
    pop rcx
    test eax, 0x00010000
    jz .done
    pause
    dec ecx
    jnz .wait
.done:
    lea rdi, [hal_ctx]
    lea esi, [ebx + 0x28]
    call hal_mmio_rd32
    mov r12d, eax                            ; AUX_STAT
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    mov dword [ipc_rep + FREP_AUX], r12d
    ; Read 4 x u32 DATA_IN (base + 0x10..0x1C) -> FREP_Q0..Q1
    xor r13d, r13d
.rd4:
    lea rdi, [hal_ctx]
    lea esi, [rbx + r13*4 + 0x10]
    call hal_mmio_rd32
    mov dword [ipc_rep + FREP_Q0 + r13*4], eax
    inc r13d
    cmp r13d, 4
    jb .rd4
    jmp .out
.bad:
    lea rdi, [ipc_rep]
    mov esi, -22
    call fd_fill_rep_hdr
.out:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

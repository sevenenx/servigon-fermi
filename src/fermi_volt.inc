; =============================================================================
; fermi_volt.inc - Safe GF108M Atomic 5-Pin GPIO VID Voltage Controller
; Authoritative sources: Linux nvkm/subdev/gpio/nv50.c & GF108 VBIOS VOLT v0x50
; Hard VBIOS clamp: VID in [17..26] (1.0625V..0.8375V, 25 mV step from 1.4875V).
; =============================================================================

NV_GPIO_VID_REG  = 0x0000E280                ; GPIO 16,17,18,20,22 = VID[0..4]
NV_GPIO_VID_MASK = 0x03030333                ; 2-bit drive+out per VID nibble
GF108_VID_MIN    = 17                        ; 1.0625V (VBIOS VMAP[7] Max Turbo)
GF108_VID_MAX    = 26                        ; 0.8375V (VBIOS VMAP[0] Idle)

; clk_get_vid(rdi=hal) -> eax = 5-bit sensed VID (0..31)
clk_get_vid:
    mov esi, NV_GPIO_VID_REG
    call hal_mmio_rd32
    xor edx, edx
    bt eax, 2                                ; GPIO 16 sense -> bit 0
    adc edx, 0
    bt eax, 6                                ; GPIO 17 sense -> bit 1
    jnc .b2
    or edx, 2
.b2:
    bt eax, 10                               ; GPIO 18 sense -> bit 2
    jnc .b3
    or edx, 4
.b3:
    bt eax, 18                               ; GPIO 20 sense -> bit 3
    jnc .b4
    or edx, 8
.b4:
    bt eax, 26                               ; GPIO 22 sense -> bit 4
    jnc .done
    or edx, 16
.done:
    mov eax, edx
    ret

; clk_set_vid_atomic(rdi=hal, esi=vid_17_26, edx=live_poll) -> eax (0=ok, -1=err)
clk_set_vid_atomic:
    cmp esi, GF108_VID_MIN
    jb .bad
    cmp esi, GF108_VID_MAX
    ja .bad
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov eax, 0x02020222                      ; oe=1, out=0 on GPIO 16,17,18,20,22
    test r12d, 1
    jz .v1
    or eax, 0x00000001
.v1:
    test r12d, 2
    jz .v2
    or eax, 0x00000010
.v2:
    test r12d, 4
    jz .v3
    or eax, 0x00000100
.v3:
    test r12d, 8
    jz .v4
    or eax, 0x00010000
.v4:
    test r12d, 16
    jz .wr
    or eax, 0x01000000
.wr:
    mov rdi, rbx
    mov esi, NV_GPIO_VID_REG
    mov edx, NV_GPIO_VID_MASK
    mov ecx, eax
    call pgraph_mask32
    test r13d, r13d
    jz .ok
    mov ecx, 200000                          ; ~2 ms VRM settle
.settle:
    pause
    dec ecx
    jnz .settle
    mov rdi, rbx
    call clk_get_vid
    cmp eax, r12d
    jne .fail_pop
.ok:
    xor eax, eax
    pop r13
    pop r12
    pop rbx
    ret
.fail_pop:
    pop r13
    pop r12
    pop rbx
.bad:
    mov eax, -1
    ret

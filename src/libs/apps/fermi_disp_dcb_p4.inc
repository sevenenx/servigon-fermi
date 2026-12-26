; fermi_disp_dcb_p4.inc - fedid_decode part 1

; int fedid_decode(const uint8_t raw[128], fedid_info_t *out)
pfunc fedid_decode
    push rbx
    push r12
    push r13
    sub rsp, 8
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    mov rbx, rdi                     ; raw
    mov r12, rsi                     ; out
    mov rdi, r12
    xor esi, esi
    mov edx, SZ_FEDID_INFO
    call PLT.memset
    mov rdi, rbx
    lea rsi, [k_edid_hdr]
    mov edx, 8
    call PLT.memcmp
    test eax, eax
    jnz .e2
    xor eax, eax
    xor ecx, ecx
.sum_l:
    add al, [rbx + rcx]
    inc ecx
    cmp ecx, 128
    jb .sum_l
    test al, al
    jnz .e3
    ; Manufacturer 3-char PNP ID
    movzx eax, byte [rbx + 8]
    shl eax, 8
    movzx edx, byte [rbx + 9]
    or eax, edx
    mov edx, eax
    shr edx, 10
    and edx, 31
    add edx, '@'
    mov [r12 + ED_MFG], dl
    mov edx, eax
    shr edx, 5
    and edx, 31
    add edx, '@'
    mov [r12 + ED_MFG + 1], dl
    and eax, 31
    add eax, '@'
    mov [r12 + ED_MFG + 2], al
    mov byte [r12 + ED_MFG + 3], 0
    movzx eax, word [rbx + 10]
    mov [r12 + ED_PROD_CODE], ax
    ; Preferred DTD at raw + 54
    lea r13, [rbx + 54]
    movzx eax, word [r13]
    imul eax, eax, 10
    mov [r12 + ED_PCLK_KHZ], eax
    movzx eax, byte [r13 + 2]
    movzx edx, byte [r13 + 4]
    mov ecx, edx
    and ecx, 0xF0
    shl ecx, 4
    or eax, ecx
    mov [r12 + ED_HACTIVE], eax
    movzx ecx, byte [r13 + 3]
    and edx, 0x0F
    shl edx, 8
    or ecx, edx                      ; hblank
    add ecx, eax
    mov [r12 + ED_HTOTAL], ecx
    movzx eax, byte [r13 + 5]
    movzx edx, byte [r13 + 7]
    mov ecx, edx
    and ecx, 0xF0
    shl ecx, 4
    or eax, ecx
    mov [r12 + ED_VACTIVE], eax
    movzx ecx, byte [r13 + 6]
    and edx, 0x0F
    shl edx, 8
    or ecx, edx                      ; vblank
    add ecx, eax
    mov [r12 + ED_VTOTAL], ecx
    movzx r8d, byte [r13 + 11]       ; dtd[11]
    movzx eax, byte [r13 + 8]
    mov edx, r8d
    and edx, 0xC0
    shl edx, 2
    or eax, edx
    mov [r12 + ED_HSYNC_OFF], eax
    movzx eax, byte [r13 + 9]
    mov edx, r8d
    and edx, 0x30
    shl edx, 4
    or eax, edx
    mov [r12 + ED_HSYNC_W], eax
    movzx ecx, byte [r13 + 10]       ; dtd[10]
    mov eax, ecx
    shr eax, 4
    and eax, 0x0F
    mov edx, r8d
    and edx, 0x0C
    shl edx, 2
    or eax, edx
    mov [r12 + ED_VSYNC_OFF], eax
    and ecx, 0x0F
    mov edx, r8d
    and edx, 0x03
    shl edx, 4
    or ecx, edx
    mov [r12 + ED_VSYNC_W], ecx
    movzx eax, byte [r13 + 17]
    mov edx, eax
    and edx, 0x18
    cmp edx, 0x18
    jne .no_sync_pol
    test eax, 0x02
    jnz .chk_vs
    mov byte [r12 + ED_NHSYNC], 1
.chk_vs:
    test eax, 0x04
    jnz .no_sync_pol
    mov byte [r12 + ED_NVSYNC], 1
.no_sync_pol:

include 'fermi_disp_dcb_p5.inc'

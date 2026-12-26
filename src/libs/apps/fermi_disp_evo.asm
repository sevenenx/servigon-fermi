; =============================================================================
; fermi_disp_evo.asm - Pure FASM2 GF108M NV_PDISP EVO Display Engine
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_disp_defs.inc'

extrn fermi_disp_rd32
extrn fermi_disp_wr32
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_dma_copy
extrn malloc
extrn free
extrn memset
extrn memcpy

section '.rodata' align 8
plobj k_mode_720p
    dd 1280, 720, 40, 1540, 260, 1650, 5, 745, 25, 750, 74250
    db 0, 0, 0, 0
pendobj k_mode_720p
plobj k_mode_1080p
    dd 1920, 1080, 44, 2112, 192, 2200, 5, 1121, 41, 1125, 148500
    db 0, 0, 0, 0
pendobj k_mode_1080p
plobj k_smpte_bars
    dd 0xFFFFFFFF, 0xFFFFFF00, 0xFF00FFFF, 0xFF00FF00
    dd 0xFFFF00FF, 0xFFFF0000, 0xFF0000FF, 0xFF101824
pendobj k_smpte_bars

section '.text' executable align 16

; void fevo_mode_720p(fevo_mode_t *m)
pfunc fevo_mode_720p
    lea rsi, [k_mode_720p]
    mov edx, SZ_FEVO_MODE
    call PLT.memcpy
    pret
pendfunc fevo_mode_720p

; void fevo_mode_1080p(fevo_mode_t *m)
pfunc fevo_mode_1080p
    lea rsi, [k_mode_1080p]
    mov edx, SZ_FEVO_MODE
    call PLT.memcpy
    pret
pendfunc fevo_mode_1080p

; void fevo_mode_from_edid(const fedid_info_t *e, fevo_mode_t *m)
pfunc fevo_mode_from_edid
    test rdi, rdi
    jz .fallback
    cmp dword [rdi + ED_VALID], 0
    je .fallback
    mov eax, [rdi + ED_HACTIVE]
    test eax, eax
    jz .fallback
    mov edx, [rdi + ED_VACTIVE]
    test edx, edx
    jz .fallback
    mov [rsi + EM_HACTIVE], eax
    mov [rsi + EM_VACTIVE], edx
    ; htotal
    mov ecx, [rdi + ED_HTOTAL]
    cmp ecx, eax
    ja .ht_ok
    lea ecx, [eax + 160]
.ht_ok:
    mov [rsi + EM_HTOTAL], ecx
    ; vtotal
    mov r8d, [rdi + ED_VTOTAL]
    cmp r8d, edx
    ja .vt_ok
    lea r8d, [edx + 30]
.vt_ok:
    mov [rsi + EM_VTOTAL], r8d
    ; hsw
    mov r9d, [rdi + ED_HSYNC_W]
    test r9d, r9d
    jnz .hsw_ok
    mov r9d, 32
.hsw_ok:
    ; hbp = (htotal > hactive + hsync_off + hsw) ? (htotal - ...) : 48
    mov r10d, eax
    add r10d, [rdi + ED_HSYNC_OFF]
    add r10d, r9d
    mov r11d, 48
    cmp ecx, r10d
    jbe .hbp_ok
    mov r11d, ecx
    sub r11d, r10d
.hbp_ok:
    ; hsync_end = hsw - 1, hblank_end = hsw + hbp - 1, hblank_start = hsw + hbp + hactive - 1
    lea ecx, [r9d - 1]
    mov [rsi + EM_HSYNC_END], ecx
    add ecx, r11d
    mov [rsi + EM_HBLANK_END], ecx
    add ecx, eax
    mov [rsi + EM_HBLANK_START], ecx
    ; vsw
    mov r9d, [rdi + ED_VSYNC_W]
    test r9d, r9d
    jnz .vsw_ok
    mov r9d, 6
.vsw_ok:
    ; vbp
    mov r10d, edx
    add r10d, [rdi + ED_VSYNC_OFF]
    add r10d, r9d
    mov r11d, 20
    cmp r8d, r10d
    jbe .vbp_ok
    mov r11d, r8d
    sub r11d, r10d
.vbp_ok:
    lea ecx, [r9d - 1]
    mov [rsi + EM_VSYNC_END], ecx
    add ecx, r11d
    mov [rsi + EM_VBLANK_END], ecx
    add ecx, edx
    mov [rsi + EM_VBLANK_START], ecx
    mov eax, [rdi + ED_PCLK_KHZ]
    test eax, eax
    jnz .pclk_ok
    mov eax, 74250
.pclk_ok:
    mov [rsi + EM_PCLK_KHZ], eax
    mov al, [rdi + ED_NHSYNC]
    mov [rsi + EM_NHSYNC], al
    mov al, [rdi + ED_NVSYNC]
    mov [rsi + EM_NVSYNC], al
    mov word [rsi + 46], 0
    pret
.fallback:
    mov rdi, rsi
    call fevo_mode_720p
    pret
pendfunc fevo_mode_from_edid

include 'fermi_disp_evo_p1b.inc'

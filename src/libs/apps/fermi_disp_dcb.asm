; =============================================================================
; fermi_disp_dcb.asm - Pure FASM2 NVIDIA VBIOS DCB 4.0 & EDID 1.3/1.4 Decoder
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_disp_defs.inc'

extrn fopen
extrn fseek
extrn ftell
extrn fread
extrn fclose
extrn malloc
extrn free
extrn memset
extrn memcmp

section '.rodata' align 8
plobj k_rb
    db 'rb', 0
pendobj k_rb
plobj k_out_analog
    db 'ANALOG', 0
pendobj k_out_analog
plobj k_out_tv
    db 'TV', 0
pendobj k_out_tv
plobj k_out_tmds
    db 'TMDS', 0
pendobj k_out_tmds
plobj k_out_lvds
    db 'LVDS', 0
pendobj k_out_lvds
plobj k_out_dp
    db 'DP', 0
pendobj k_out_dp
plobj k_out_eol
    db 'EOL', 0
pendobj k_out_eol
plobj k_out_other
    db 'OTHER', 0
pendobj k_out_other
plobj k_conn_vga
    db 'VGA', 0
pendobj k_conn_vga
plobj k_conn_dvii
    db 'DVI-I', 0
pendobj k_conn_dvii
plobj k_conn_dvid
    db 'DVI-D', 0
pendobj k_conn_dvid
plobj k_conn_lvds
    db 'LVDS', 0
pendobj k_conn_lvds
plobj k_conn_dp
    db 'DP/mDP', 0
pendobj k_conn_dp
plobj k_conn_edp
    db 'eDP', 0
pendobj k_conn_edp
plobj k_conn_hdmi
    db 'HDMI-A', 0
pendobj k_conn_hdmi
plobj k_conn_unk
    db 'UNKNOWN', 0
pendobj k_conn_unk
plobj k_hpd_fn
    db 0x07, 0x08, 0x51, 0x52, 0x5E, 0x5F, 0x60
pendobj k_hpd_fn
plobj k_edid_hdr
    db 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00
pendobj k_edid_hdr

section '.text' executable align 16

pfunc fdcb_out_type_name
    movzx eax, dil
    cmp eax, 0
    jne .c1
    lea rax, [k_out_analog]
    pret
.c1:
    cmp eax, 1
    jne .c2
    lea rax, [k_out_tv]
    pret
.c2:
    cmp eax, 2
    jne .c3
    lea rax, [k_out_tmds]
    pret
.c3:
    cmp eax, 3
    jne .c6
    lea rax, [k_out_lvds]
    pret
.c6:
    cmp eax, 6
    jne .c14
    lea rax, [k_out_dp]
    pret
.c14:
    cmp eax, 14
    jne .def
    lea rax, [k_out_eol]
    pret
.def:
    lea rax, [k_out_other]
    pret
pendfunc fdcb_out_type_name

pfunc fdcb_conn_type_name
    movzx eax, dil
    cmp eax, 0x00
    jne .c30
    lea rax, [k_conn_vga]
    pret
.c30:
    cmp eax, 0x30
    jne .c31
    lea rax, [k_conn_dvii]
    pret
.c31:
    cmp eax, 0x31
    jne .c40
    lea rax, [k_conn_dvid]
    pret
.c40:
    cmp eax, 0x40
    jne .c46
    lea rax, [k_conn_lvds]
    pret
.c46:
    cmp eax, 0x46
    jne .c47
    lea rax, [k_conn_dp]
    pret
.c47:
    cmp eax, 0x47
    jne .c61
    lea rax, [k_conn_edp]
    pret
.c61:
    cmp eax, 0x61
    jne .def
    lea rax, [k_conn_hdmi]
    pret
.def:
    lea rax, [k_conn_unk]
    pret
pendfunc fdcb_conn_type_name

include 'fermi_disp_dcb_p2.inc'

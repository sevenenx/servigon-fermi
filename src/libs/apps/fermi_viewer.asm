; =============================================================================
; fermi_viewer.asm - Pure FASM2 Real-Time GF108M 0x9197 3D Presenter
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_viewer_defs.inc'

extrn getenv
extrn strcmp
extrn atoi
extrn malloc
extrn calloc
extrn free
extrn memset
extrn memcpy
extrn printf
extrn fprintf
extrn snprintf
extrn stderr
extrn clock_gettime
extrn sinf
extrn cosf
extrn tanf
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_info
extrn fermi_alloc
extrn fermi_write
extrn fermi_3d_init
extrn fermi_3d_upload_tex
extrn fermi_3d_render
extrn fermi_3d_read_rgba
extrn fermi_prime_init
extrn fermi_prime_present_xrgb
extrn fermi_prime_fini
extrn fv_wl_open
extrn fv_wl_present_xrgb
extrn fv_wl_poll_closed
extrn fv_wl_close
extrn fv_x11_open
extrn fv_x11_present_xrgb
extrn fv_x11_poll_closed
extrn fv_x11_close

section '.rodata' align 16
plobj k_f32_neg0
    dd 0x80000000, 0, 0, 0
pendobj k_f32_neg0
plobj k_f32_1
    dd 0x3F800000               ; 1.0f
pendobj k_f32_1
plobj k_f32_n1
    dd 0xBF800000               ; -1.0f
pendobj k_f32_n1
plobj k_f32_2
    dd 0x40000000               ; 2.0f
pendobj k_f32_2
plobj k_f32_4
    dd 0x40800000               ; 4.0f
pendobj k_f32_4
plobj k_f32_pi
    dd 0x40490FDB               ; 3.14159265f
pendobj k_f32_pi
plobj k_f32_tau
    dd 0x40C90FDB               ; 6.2831853f
pendobj k_f32_tau
plobj k_f32_deg_hr
    dd 0x3C0EFA35               ; pi / 360.0f
pendobj k_f32_deg_hr
plobj k_f32_055
    dd 0x3F0CCCCD               ; 0.55f
pendobj k_f32_055
plobj k_f32_040
    dd 0x3ECCCCCD               ; 0.40f
pendobj k_f32_040
plobj k_f32_050
    dd 0x3F000000               ; 0.50f
pendobj k_f32_050
plobj k_f32_035
    dd 0x3EB33333               ; 0.35f
pendobj k_f32_035
plobj k_f32_140
    dd 0x3FB33333               ; 1.4f
pendobj k_f32_140
plobj k_f32_062
    dd 0x3F1EB852               ; 0.62f
pendobj k_f32_062
plobj k_f32_240
    dd 0x4019999A               ; 2.4f
pendobj k_f32_240
plobj k_f32_n018
    dd 0xBE3851EC               ; -0.18f
pendobj k_f32_n018
plobj k_f32_012
    dd 0x3DF5C28F               ; 0.12f
pendobj k_f32_012
plobj k_f32_070
    dd 0x3F333333               ; 0.7f
pendobj k_f32_070
plobj k_f32_110
    dd 0x3F8CCCCD               ; 1.1f
pendobj k_f32_110
plobj k_f32_065
    dd 0x3F266666               ; 0.65f
pendobj k_f32_065
plobj k_f32_090
    dd 0x3F666666               ; 0.9f
pendobj k_f32_090
plobj k_f32_n005
    dd 0xBD4CCCCD               ; -0.05f
pendobj k_f32_n005
plobj k_f32_018
    dd 0x3E3851EC               ; 0.18f
pendobj k_f32_018
plobj k_f32_130
    dd 0x3FA66666               ; 1.3f
pendobj k_f32_130
plobj k_f32_006
    dd 0x3D75C28F               ; 0.06f
pendobj k_f32_006
plobj k_f32_008
    dd 0x3DA3D70A               ; 0.08f
pendobj k_f32_008
align 8
plobj k_d_1e_9
    dq 0x3E112E0BE826D695       ; 1e-9
pendobj k_d_1e_9
plobj k_d_1e6
    dq 0x412E848000000000       ; 1e6
pendobj k_d_1e6
plobj k_d_1e_4
    dq 0x3F1A36E2EB1C432D       ; 1e-4
pendobj k_d_1e_4
plobj k_eye
    dd 0x00000000, 0x3FACCCCD, 0x40733333       ; 0, 1.35, 3.8
pendobj k_eye
plobj k_ctr
    dd 0x00000000, 0xBD4CCCCD, 0x00000000       ; 0, -0.05, 0
pendobj k_ctr
plobj k_light
    dd 0x3EE66666, 0x3F3851EC, 0x3F07AE14       ; 0.45, 0.72, 0.53
pendobj k_light
plobj k_clr
    dd 0x3CF5C28F, 0x3D4CCCCD, 0x3DE147AE, 0x3F800000 ; 0.03,0.05,0.11,1.0
pendobj k_clr
plobj k_floor_v
    dd 0xC04CCCCD, 0xBF866666, 0x404CCCCD, 0x3F800000
    dd 0, 0x3F800000, 0, 0, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000
    dd 0, 0, 0, 0
    dd 0x404CCCCD, 0xBF866666, 0x404CCCCD, 0x3F800000
    dd 0, 0x3F800000, 0, 0, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000
    dd 0x40400000, 0, 0, 0
    dd 0x404CCCCD, 0xBF866666, 0xC04CCCCD, 0x3F800000
    dd 0, 0x3F800000, 0, 0, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000
    dd 0x40400000, 0x40400000, 0, 0
    dd 0xC04CCCCD, 0xBF866666, 0xC04CCCCD, 0x3F800000
    dd 0, 0x3F800000, 0, 0, 0x3F800000, 0x3F800000, 0x3F800000, 0x3F800000
    dd 0, 0x40400000, 0, 0
pendobj k_floor_v
plobj k_floor_idx
    dd 0, 1, 2, 0, 2, 3
pendobj k_floor_idx

include 'fermi_viewer_str.inc'

section '.text' executable align 16

include 'fermi_viewer_math.inc'

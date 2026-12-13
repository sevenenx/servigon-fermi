; =============================================================================
; fp_color3d_sm21.asm - GF108 0x9197 Hardware Fragment Shader (SPHV2 + sm_21)
;   Perspective-correct hardware interpolation of v_color (a[0x80..0x8C]) using
;   1/w (a[0x7C]) -> outputs RGBA8_UNORM color in R0..R3 to hardware ROP (RT0)!
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

; 80-byte GF100 SPHv2 Fragment Shader Header (20 x u32, exact Mesa nvc0_fp_gen_header)
sph_fp:
    dd 0x00021462                            ; [0]  FP stage (0x20062 | (5<<10))
    dd 0, 0, 0, 0                            ; [1..4]
    dd 0x80000000                            ; [5]  FRAG_COORD_UMASK.w = 1 (required!)
    dd 0x000000AA                            ; [6]  a[0x80..0x8C] = PERSPECTIVE (2) x 4
    dd 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0       ; [7..17]
    dd 0x0000000F                            ; [18] RT0 color output mask = RGBA
    dd 0                                     ; [19]

fp_entry:
    nv_ipa_pass    4, 0x07C                  ; r4 = gl_FragCoord.w (1/w)
    nv_mufu_rcp    4, 4                      ; r4 = w
    nv_ipa_mul     0, 0x080, 4               ; r0 = R (perspective-correct!)
    nv_ipa_mul     1, 0x084, 4               ; r1 = G
    nv_ipa_mul     2, 0x088, 4               ; r2 = B
    nv_ipa_mul     3, 0x08C, 4               ; r3 = A
    nv_exit

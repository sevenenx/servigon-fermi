; =============================================================================
; vp_color3d_sm21.asm - GF108 0x9197 Hardware Vertex Shader (SPHV2 + sm_21 SASS)
;   Reads Attr0 (a[0x80]: clip-space XYZW) + Attr1 (a[0x90]: RGBA color),
;   exports gl_Position (a[0x70]) + v_color (a[0x80]). 80B SPHv2 + 5 insns!
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

; 80-byte GF100 SPHv2 Vertex Shader Header (20 x u32, exact Mesa nvc0_vp_gen_header)
sph_vp:
    dd 0x00020461                            ; [0]  VP_B stage (0x20061 | (1<<10))
    dd 0, 0, 0                               ; [1..3]
    dd 0x000FF000                            ; [4]  oread min/max
    dd 0                                     ; [5]  inputs 0..31
    dd 0x000000FF                            ; [6]  inputs 32..39 = a[0x80..0x9F]
    dd 0, 0, 0, 0, 0, 0                      ; [7..12]
    dd 0x000FF000                            ; [13] outputs gl_Pos[0x70] + v_col[0x80]
    dd 0, 0, 0, 0, 0, 0                      ; [14..19]

vp_entry:
    nv_ald128      0, 0x080                  ; r0..3 = Attr0 (XYZW)
    nv_ald128      4, 0x090                  ; r4..7 = Attr1 (RGBA)
    nv_ast128      0x070, 0                  ; gl_Position = r0..3
    nv_ast128      0x080, 4                  ; v_color     = r4..7
    nv_exit

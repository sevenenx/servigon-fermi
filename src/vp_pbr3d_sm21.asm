; =============================================================================
; vp_pbr3d_sm21.asm - GF108 0x9197 Vertex Shader for Blinn-Phong + Textured 3D
;   Inputs (64 B/vtx):
;     Attr0 a[0x80]: model pos (x,y,z,1)   Attr1 a[0x90]: model normal (nx,ny,nz,0)
;     Attr2 a[0xA0]: color RGBA            Attr3 a[0xB0]: texcoord (u,v,0,0)
;   VP CB0 (128 B @ FD_VA_CB0):
;     CB0[0x00..0x3C]: 4x4 MVP   (row-major)
;     CB0[0x40..0x7C]: 4x4 Model (row-major; transforms world pos & 3x3 normal)
;   Outputs:
;     a[0x70]=gl_Position  a[0x80]=v_world  a[0x90]=v_norm  a[0xA0]=v_col  a[0xB0]=v_uv
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

; 80-byte GF100 SPHv2 Vertex Shader Header
sph_vp_pbr:
    dd 0x00020461                            ; [0]  VP_B stage
    dd 0, 0, 0                               ; [1..3]
    dd 0                                     ; [4]  oread
    dd 0                                     ; [5]  inputs 0..31
    dd 0x0000FFFF                            ; [6]  inputs 32..47 = a[0x80..0xBF]
    dd 0, 0, 0, 0, 0, 0                      ; [7..12]
    dd 0xFFFFF000                            ; [13] outputs a[0x70..0xBC] (20 floats)
    dd 0, 0, 0, 0, 0, 0                      ; [14..19]

vp_pbr_entry:
    nv_ald128      0,  0x080                 ; r0..3   = pos (x,y,z,w)
    nv_ald128      4,  0x090                 ; r4..7   = norm (nx,ny,nz,0)
    nv_ald128      8,  0x0A0                 ; r8..11  = col (r,g,b,a)
    nv_ald128      12, 0x0B0                 ; r12..15 = uv (u,v,0,0)

    ; 1. Clip-space position: r16..19 = MVP (CB0[0x00..0x3C]) * pos
    rept 4 row:0
        nv_ldc32   28, 0, (row * 16 + 0)
        nv_ldc32   29, 0, (row * 16 + 4)
        nv_ldc32   30, 0, (row * 16 + 8)
        nv_ldc32   31, 0, (row * 16 + 12)
        nv_fmul    (16 + row), 28, 0
        nv_ffma    (16 + row), 29, 1, (16 + row)
        nv_ffma    (16 + row), 30, 2, (16 + row)
        nv_ffma    (16 + row), 31, 3, (16 + row)
    end rept

    ; 2. World-space position: r20..23 = Model (CB0[0x40..0x7C]) * pos
    rept 4 row:0
        nv_ldc32   28, 0, (0x40 + row * 16 + 0)
        nv_ldc32   29, 0, (0x40 + row * 16 + 4)
        nv_ldc32   30, 0, (0x40 + row * 16 + 8)
        nv_ldc32   31, 0, (0x40 + row * 16 + 12)
        nv_fmul    (20 + row), 28, 0
        nv_ffma    (20 + row), 29, 1, (20 + row)
        nv_ffma    (20 + row), 30, 2, (20 + row)
        nv_ffma    (20 + row), 31, 3, (20 + row)
    end rept

    ; 3. World-space normal: r24..26 = Model3x3 * norm, r27 = 0.0
    rept 3 row:0
        nv_ldc32   28, 0, (0x40 + row * 16 + 0)
        nv_ldc32   29, 0, (0x40 + row * 16 + 4)
        nv_ldc32   30, 0, (0x40 + row * 16 + 8)
        nv_fmul    (24 + row), 28, 4
        nv_ffma    (24 + row), 29, 5, (24 + row)
        nv_ffma    (24 + row), 30, 6, (24 + row)
    end rept
    nv_mov         27, NV_RZ

    nv_ast128      0x070, 16                 ; gl_Position
    nv_ast128      0x080, 20                 ; v_world
    nv_ast128      0x090, 24                 ; v_norm
    nv_ast128      0x0A0, 8                  ; v_col
    nv_ast128      0x0B0, 12                 ; v_uv
    nv_exit

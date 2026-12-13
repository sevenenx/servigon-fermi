; =============================================================================
; vp_mvp3d_sm21.asm - GPU 4x4 MVP Matrix + Lambertian Lit 3D Vertex Shader
;   Attr0 a[0x80]: model pos (x,y,z,1)   Attr1 a[0x90]: world normal (nx,ny,nz,0)
;   Attr2 a[0xA0]: material RGBA         CB0[0x00..0x3C]: 4x4 MVP (row-major)
;   CB0[0x40..0x4C]: light dir (lx,ly,lz,ambient)  CB0[0x50]: diffuse_scale
;   Exports gl_Position a[0x70] + lit v_color a[0x80] to GF108 0x9197!
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

; 80-byte GF100 SPHv2 Vertex Shader Header
sph_vp_mvp:
    dd 0x00020461                            ; [0]  VP_B stage
    dd 0, 0, 0                               ; [1..3]
    dd 0x000FF000                            ; [4]  oread min/max
    dd 0                                     ; [5]  inputs 0..31
    dd 0x00000FFF                            ; [6]  inputs 32..43 = a[0x80..0xAF]
    dd 0, 0, 0, 0, 0, 0                      ; [7..12]
    dd 0x000FF000                            ; [13] outputs gl_Pos[0x70] + v_col[0x80]
    dd 0, 0, 0, 0, 0, 0                      ; [14..19]

vp_mvp_entry:
    nv_ald128      0,  0x080                 ; r0..3  = pos (x, y, z, w)
    nv_ald128      4,  0x090                 ; r4..7  = normal (nx, ny, nz, 0)
    nv_ald128      8,  0x0A0                 ; r8..11 = material (r, g, b, a)

    ; Clip-space transform: r12..15 = MVP (4x4 in CB0[0x00..0x3C]) * r0..3
    rept 4 row:0
        nv_ldc32   16, 0, (row * 16 + 0)
        nv_ldc32   17, 0, (row * 16 + 4)
        nv_ldc32   18, 0, (row * 16 + 8)
        nv_ldc32   19, 0, (row * 16 + 12)
        nv_fmul    (12 + row), 16, 0
        nv_ffma    (12 + row), 17, 1, (12 + row)
        nv_ffma    (12 + row), 18, 2, (12 + row)
        nv_ffma    (12 + row), 19, 3, (12 + row)
    end rept

    ; Hardware GPU Lambertian diffuse + ambient lighting:
    ;   shade = clamp(max(0.0, dot(N, L)) * diffuse + ambient, 0.0, 1.0)
    nv_ldc32       16, 0, 0x0040             ; lx
    nv_ldc32       17, 0, 0x0044             ; ly
    nv_ldc32       18, 0, 0x0048             ; lz
    nv_ldc32       19, 0, 0x004C             ; ambient
    nv_ldc32       20, 0, 0x0050             ; diffuse_scale
    nv_fmul        21, 4, 16
    nv_ffma        21, 5, 17, 21
    nv_ffma        21, 6, 18, 21
    nv_fmax        21, 21, NV_RZ             ; max(0.0, dot(N, L))
    nv_ffma        21, 21, 20, 19            ; ndotl * diffuse + ambient
    nv_mov32i      22, 0x3F800000            ; 1.0f
    nv_fmin        21, 21, 22                ; clamp <= 1.0f

    nv_fmul        8,  8,  21                ; lit R
    nv_fmul        9,  9,  21                ; lit G
    nv_fmul        10, 10, 21                ; lit B

    nv_ast128      0x070, 12                 ; gl_Position = r12..15
    nv_ast128      0x080, 8                  ; v_color     = r8..11
    nv_exit

; =============================================================================
; fp_phong_tex_sm21.asm - 20-GPR (100% Occupancy) Blinn-Phong + Hardware TEX FP
;   Inputs (perspective-correct IPA.MUL):
;     a[0x80]: v_world (wx,wy,wz)   a[0x90]: v_norm (nx,ny,nz)
;     a[0xA0]: v_col   (r,g,b,a)    a[0xB0]: v_uv   (u,v)
;   FP CB0 (@ FD_VA_CB0+0x100, CB_BIND(4)=0x2490):
;     [0x00..0x0C]: light_dir (lx,ly,lz, ambient)
;     [0x10..0x1C]: cam_pos   (cx,cy,cz, diffuse_k)
;     [0x20..0x2C]: (spec_k, tex_weight, alpha_mul, 0.0)
;   Uses ONLY R0..R19 (20 GPRs -> full 48 warps/SM occupancy on GF108M!)
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

sph_fp_phong:
    dd 0x00021462                            ; [0]  FP stage
    dd 0, 0, 0, 0                            ; [1..4]
    dd 0x80000000                            ; [5]  FRAG_COORD_UMASK.w = 1
    dd 0xAAAAAAAA                            ; [6]  a[0x80..0xBC] = PERSPECTIVE x 16
    dd 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0       ; [7..17]
    dd 0x0000000F                            ; [18] RT0 RGBA output
    dd 0                                     ; [19]

fp_phong_entry:
    nv_ipa_pass    4,  0x07C                 ; r4 = 1/w
    nv_mufu_rcp    4,  4                     ; r4 = w

    ; Interpolate UV FIRST into r12..13 (2-reg aligned) & fire HW TEX early to hide latency!
    nv_ipa_mul     12, 0x0B0, 4              ; r12 = u
    nv_ipa_mul     13, 0x0B4, 4              ; r13 = v
    nv_tex2d       16, 12, 0, 0              ; r16..19 = tex2D(t[0], s[0], uv) [in flight!]

    ; Hide TEX latency while interpolating world pos, normal, and vertex color!
    nv_ipa_mul     5,  0x080, 4              ; r5..7  = world pos
    nv_ipa_mul     6,  0x084, 4
    nv_ipa_mul     7,  0x088, 4
    nv_ipa_mul     8,  0x090, 4              ; r8..10 = normal
    nv_ipa_mul     9,  0x094, 4
    nv_ipa_mul     10, 0x098, 4
    nv_ipa_mul     0,  0x0A0, 4              ; r0..3  = v_col (r,g,b,a)
    nv_ipa_mul     1,  0x0A4, 4
    nv_ipa_mul     2,  0x0A8, 4
    nv_ipa_mul     3,  0x0AC, 4

    ; Normalize N in r8..10 (r4 = 1e-6f, r11 = rsqrt)
    nv_mov32i      4,  0x358637BD            ; 1e-6f
    nv_ffma        11, 8,  8,  4
    nv_ffma        11, 9,  9,  11
    nv_ffma        11, 10, 10, 11
    nv_mufu_rsqrt  11, 11
    nv_fmul        8,  8,  11
    nv_fmul        9,  9,  11
    nv_fmul        10, 10, 11

    ; View vector V = normalize(cam_pos - world_pos) in r5..7
    nv_ldc32       12, 0, 0x0010             ; cx
    nv_ldc32       13, 0, 0x0014             ; cy
    nv_ldc32       14, 0, 0x0018             ; cz
    nv_fsub        5,  12, 5
    nv_fsub        6,  13, 6
    nv_fsub        7,  14, 7
    nv_ffma        11, 5,  5,  4
    nv_ffma        11, 6,  6,  11
    nv_ffma        11, 7,  7,  11
    nv_mufu_rsqrt  11, 11
    nv_fmul        5,  5,  11
    nv_fmul        6,  6,  11
    nv_fmul        7,  7,  11

    ; Load L (r12..14) -> Diffuse in r15 & Half-vector H = normalize(L + V) in r5..7
    nv_ldc32       12, 0, 0x0000             ; lx
    nv_ldc32       13, 0, 0x0004             ; ly
    nv_ldc32       14, 0, 0x0008             ; lz
    nv_fmul        15, 8,  12
    nv_ffma        15, 9,  13, 15
    nv_ffma        15, 10, 14, 15
    nv_fmax        15, 15, NV_RZ             ; ndotl
    nv_fadd        5,  5,  12
    nv_fadd        6,  6,  13
    nv_fadd        7,  7,  14
    nv_ffma        11, 5,  5,  4
    nv_ffma        11, 6,  6,  11
    nv_ffma        11, 7,  7,  11
    nv_mufu_rsqrt  11, 11
    nv_fmul        5,  5,  11
    nv_fmul        6,  6,  11
    nv_fmul        7,  7,  11

    ; Specular = pow(max(0, dot(N, H)), 16) * spec_k -> r11
    nv_fmul        11, 8,  5
    nv_ffma        11, 9,  6,  11
    nv_ffma        11, 10, 7,  11
    nv_fmax        11, 11, NV_RZ
    nv_fmul        11, 11, 11                ; ^2
    nv_fmul        11, 11, 11                ; ^4
    nv_fmul        11, 11, 11                ; ^8
    nv_fmul        11, 11, 11                ; ^16
    nv_ldc32       12, 0, 0x0020             ; spec_k
    nv_fmul        11, 11, 12

    ; Finish diffuse lit = ndotl * diffuse_k + ambient -> r15
    nv_ldc32       12, 0, 0x000C             ; ambient
    nv_ldc32       13, 0, 0x001C             ; diffuse_k
    nv_ffma        15, 15, 13, 12

    ; Blend texture (r16..18 ready!) with v_col (r0..2), shade & clamp <= 1.0
    nv_ldc32       12, 0, 0x0024             ; tex_weight
    nv_mov32i      13, 0x3F800000            ; 1.0f
    nv_fsub        14, 13, 12                ; 1.0 - tex_weight
    nv_ffma        16, 16, 12, 14
    nv_ffma        17, 17, 12, 14
    nv_ffma        18, 18, 12, 14
    nv_fmul        0,  0,  16
    nv_fmul        1,  1,  17
    nv_fmul        2,  2,  18
    nv_ffma        0,  0,  15, 11
    nv_ffma        1,  1,  15, 11
    nv_ffma        2,  2,  15, 11
    nv_fmin        0,  0,  13
    nv_fmin        1,  1,  13
    nv_fmin        2,  2,  13
    nv_ldc32       12, 0, 0x0028             ; alpha_mul
    nv_fmul        3,  3,  12
    nv_exit

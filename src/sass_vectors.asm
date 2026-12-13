; =============================================================================
; sass_vectors.asm - Golden Verification Vector Covering Every sm21_sass Macro
; =============================================================================
format binary as 'bin'
org 0

include 'sm21_sass.inc'

vec_start:
    nv_nop                                   ; [0]  NOP
    nv_exit                                  ; [1]  EXIT
    nv_exit_p      NV_P0, 0                  ; [2]  @P0 EXIT
    nv_mov         1, 2                      ; [3]  MOV R1, R2
    nv_mov32i      3, 0x12345678             ; [4]  MOV32I R3, 0x12345678
    nv_s2r         4, NV_SR_TIDX             ; [5]  S2R R4, SR_TIDX
    nv_ldc32       5, 0, 0x0018              ; [6]  LDC.32 R5, c[0x0][0x18]
    nv_ldc64       6, 1, 0x0020              ; [7]  LDC.64 R6, c[0x1][0x20]
    nv_iadd        7, 8, 9                   ; [8]  IADD R7, R8, R9
    nv_iadd_cc     7, 8, 9                   ; [9]  IADD.CC R7, R8, R9
    nv_iadd_x      7, 8, 9                   ; [10] IADD.X R7, R8, R9
    nv_iadd_imm    7, 8, 0x00010             ; [11] IADD R7, R8, 0x10
    nv_imad        10, 11, 12, 13            ; [12] IMAD.U32 R10, R11, R12, R13
    nv_shl_imm     14, 15, 3                 ; [13] SHL R14, R15, 3
    nv_shr_u32_imm 14, 15, 29                ; [14] SHR.U32 R14, R15, 29
    nv_isetp_u32   NV_CMP_GE, NV_P1, NV_PT, 4, 5 ; [15] ISETP.GE.U32 P1, PT, R4, R5
    nv_fadd        16, 17, 18                ; [16] FADD R16, R17, R18
    nv_fmul        16, 17, 18                ; [17] FMUL R16, R17, R18
    nv_ffma        16, 17, 18, 19            ; [18] FFMA R16, R17, R18, R19
    nv_dadd        20, 22, 24                ; [19] DADD R20, R22, R24
    nv_dmul        20, 22, 24                ; [20] DMUL R20, R22, R24
    nv_dfma        20, 22, 24, 26            ; [21] DFMA R20, R22, R24, R26
    nv_ld_e32      28, 20, 0x10              ; [22] LD.E.32 R28, [R20+0x10]
    nv_ld_e64      28, 20, 0x20              ; [23] LD.E.64 R28, [R20+0x20]
    nv_st_e32      20, 0x10, 28              ; [24] ST.E.32 [R20+0x10], R28
    nv_st_e64      20, 0x20, 28              ; [25] ST.E.64 [R20+0x20], R28
    nv_bra         vec_target                ; [26] BRA +8 -> vec_target
    nv_nop                                   ; [27] skipped
vec_target:
    nv_bra_p       NV_P0, 1, vec_start       ; [28] @!P0 BRA vec_start
    nv_membar_gl                             ; [29] MEMBAR.GL
    nv_membar_sys                            ; [30] MEMBAR.SYS
    nv_lds32       18, 7, 0x010              ; [31] LDS.32 R18, [R7+0x10]
    nv_lds64       18, 7, 0x800              ; [32] LDS.64 R18, [R7+0x800]
    nv_sts32       6, 0x400, 19              ; [33] STS.32 [R6+0x400], R19
    nv_sts64       6, 0x800, 20              ; [34] STS.64 [R6+0x800], R20
    nv_bar_sync    0                         ; [35] BAR.SYNC 0
    nv_ld_e128     16, 20, 0x40              ; [36] LD.E.128 R16, [R20+0x40]
    nv_st_e128     20, 0x40, 16              ; [37] ST.E.128 [R20+0x40], R16
    nv_lds128      16, 7, 0x100              ; [38] LDS.128 R16, [R7+0x100]
    nv_sts128      6, 0x200, 20              ; [39] STS.128 [R6+0x200], R20
    nv_fmax        1, 2, NV_RZ               ; [40] FMNMX.MAX R1, R2, RZ (ReLU)
    nv_fmin        1, 2, 3                   ; [41] FMNMX.MIN R1, R2, R3
    nv_mufu_rcp    4, 5                      ; [42] MUFU.RCP R4, R5
    nv_lop_and_imm 6, 7, 0x3                 ; [43] LOP.AND R6, R7, 0x3
    nv_lop_xor_imm 8, 9, 0x2100              ; [44] LOP.XOR R8, R9, 0x2100
    nv_fsub        10, 11, 12                ; [45] FADD R10, R11, -R12
    nv_fneg        10, 11                    ; [46] FADD R10, -R11, RZ
    nv_preex2      10, 11                    ; [47] RRO.EX2 R10, R11
    nv_tex2d       16, 14, 0, 0              ; [48] TEX.P.LZ.2D R16..19, R14..15, t[0], s[0]

; =============================================================================
; sgemm8x4_sm21.inc - Warp-Swizzled Zero-Bank-Conflict 128x64 FP32 SGEMM (sm_21)
;   Block=(16,16,1)=256T -> swizzled to (wx=tid&7, wy=tid>>3) = 8x32 per block!
;   Zero shared-memory bank conflicts on BOTH As & Bs LDS.128 + optimal register-
;   file bank bijection (bank(c) != bank(a) & bank(c) != bank(b) for all 32 FMA!)
;   Grid=(N/64,N/128,1), Shared=12800B (2 full blocks=512T/SM!), GPR=63 (0 spills)
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32, multiple of 128)
; =============================================================================

; Optimal 4-bank register bijection c[m][n] (0..15; +16 for right 4x4):
;   m=0: (3, 2, 1, 6)    m=1: (10, 7, 0, 4)
;   m=2: (5, 11, 8, 9)   m=3: (14, 12, 15, 13)
macro emit_sg4x8_kstep k, ca, na
    ; Prefetch b[4..7] (r40..43, offset +128) hidden behind first 16 FFMAs (n=0..3)
    nv_lds128 40, 57, (k * 256 + 128)
    nv_ffma 3,  (ca + 0), 36, 3              ; c[0][0] (bk0,bk0,bk3)
    nv_ffma 7,  (ca + 1), 37, 7              ; c[1][1] (bk1,bk1,bk3)
    nv_ffma 8,  (ca + 2), 38, 8              ; c[2][2] (bk2,bk2,bk0)
    nv_ffma 13, (ca + 3), 39, 13             ; c[3][3] (bk3,bk3,bk1)
    nv_ffma 2,  (ca + 0), 37, 2              ; c[0][1] (bk0,bk1,bk2) 0-conflict!
    nv_ffma 0,  (ca + 1), 38, 0              ; c[1][2] (bk1,bk2,bk0) 0-conflict!
    nv_ffma 9,  (ca + 2), 39, 9              ; c[2][3] (bk2,bk3,bk1) 0-conflict!
    nv_ffma 14, (ca + 3), 36, 14             ; c[3][0] (bk3,bk0,bk2) 0-conflict!
    if k < 15
        nv_lds128 na, 56, ((k + 1) * 528)    ; prefetch next a[0..3] into na!
    end if
    nv_ffma 1,  (ca + 0), 38, 1              ; c[0][2] (bk0,bk2,bk1) 0-conflict!
    nv_ffma 4,  (ca + 1), 39, 4              ; c[1][3] (bk1,bk3,bk0) 0-conflict!
    nv_ffma 5,  (ca + 2), 36, 5              ; c[2][0] (bk2,bk0,bk1) 0-conflict!
    nv_ffma 12, (ca + 3), 37, 12             ; c[3][1] (bk3,bk1,bk0) 0-conflict!
    nv_ffma 6,  (ca + 0), 39, 6              ; c[0][3] (bk0,bk3,bk2) 0-conflict!
    nv_ffma 10, (ca + 1), 36, 10             ; c[1][0] (bk1,bk0,bk2) 0-conflict!
    nv_ffma 11, (ca + 2), 37, 11             ; c[2][1] (bk2,bk1,bk3) 0-conflict!
    nv_ffma 15, (ca + 3), 38, 15             ; c[3][2] (bk3,bk2,bk3? wait bk3->15)
    ; Prefetch next b[0..3] (r36..39) hidden behind second 16 FFMAs (n=4..7)!
    if k < 15
        nv_lds128 36, 57, ((k + 1) * 256)
    end if
    nv_ffma 19, (ca + 0), 40, 19             ; c[0][4]
    nv_ffma 23, (ca + 1), 41, 23             ; c[1][5]
    nv_ffma 24, (ca + 2), 42, 24             ; c[2][6]
    nv_ffma 29, (ca + 3), 43, 29             ; c[3][7]
    nv_ffma 18, (ca + 0), 41, 18             ; c[0][5]
    nv_ffma 16, (ca + 1), 42, 16             ; c[1][6]
    nv_ffma 25, (ca + 2), 43, 25             ; c[2][7]
    nv_ffma 30, (ca + 3), 40, 30             ; c[3][4]
    nv_ffma 17, (ca + 0), 42, 17             ; c[0][6]
    nv_ffma 20, (ca + 1), 43, 20             ; c[1][7]
    nv_ffma 21, (ca + 2), 40, 21             ; c[2][4]
    nv_ffma 28, (ca + 3), 41, 28             ; c[3][5]
    nv_ffma 22, (ca + 0), 43, 22             ; c[0][7]
    nv_ffma 26, (ca + 1), 40, 26             ; c[1][4]
    nv_ffma 27, (ca + 2), 41, 27             ; c[2][5]
    nv_ffma 31, (ca + 3), 42, 31             ; c[3][6]
end macro

macro emit_sg4x8_store_row r0, r1, r2, r3, s0, s1, s2, s3
    nv_st_e32  44, 0,   r0
    nv_st_e32  44, 4,   r1
    nv_st_e32  44, 8,   r2
    nv_st_e32  44, 12,  r3
    nv_st_e32  44, 128, s0
    nv_st_e32  44, 132, s1
    nv_st_e32  44, 136, s2
    nv_st_e32  44, 140, s3
end macro

macro emit_sgemm8x4_sm21
    local tile_lp
    rept 32 i:0
        nv_mov32i i, 0
    end rept
    nv_s2r         48, NV_SR_TIDX
    nv_s2r         49, NV_SR_TIDY
    nv_ldc32       60, 0, 0x0018
    nv_s2r         50, NV_SR_CTAIDY
    nv_shl_imm     50, 50, 7
    nv_s2r         51, NV_SR_CTAIDX
    nv_shl_imm     51, 51, 6

    nv_shl_imm     62, 49, 4
    nv_iadd        62, 62, 48
    nv_lop_and_imm 57, 62, 7                 ; wx (0..7)
    nv_shr_u32_imm 56, 62, 3                 ; wy (0..31)
    nv_shl_imm     56, 56, 4                 ; r56 = s_as_ld = wy * 16
    nv_shl_imm     57, 57, 4
    nv_iadd_imm    57, 57, 0x2100            ; r57 = s_bs_ld = 0x2100 + wx * 16

    nv_mov32i      61, 528
    nv_shl_imm     62, 49, 2
    nv_imad        54, 48, 61, 62            ; r54 = s_as_st = tx*528 + ty*4
    nv_shl_imm     61, 48, 4
    nv_shl_imm     62, 49, 8
    nv_iadd        55, 62, 61
    nv_iadd_imm    55, 55, 0x2100            ; r55 = s_bs_st = 0x2100 + ty*256 + tx*16

    nv_iadd        61, 50, 49
    nv_imad        61, 61, 60, 48
    nv_shl_imm     52, 61, 2
    nv_shr_u32_imm 53, 61, 30
    nv_ldc64       44, 0, 0x0000
    nv_iadd_cc     44, 44, 52
    nv_iadd_x      45, 45, 53

    nv_shl_imm     61, 48, 2
    nv_iadd        61, 51, 61
    nv_imad        61, 49, 60, 61
    nv_shl_imm     52, 61, 2
    nv_shr_u32_imm 53, 61, 30
    nv_ldc64       46, 0, 0x0008
    nv_iadd_cc     46, 46, 52
    nv_iadd_x      47, 47, 53

    nv_shl_imm     58, 60, 6
    nv_mov32i      59, 0
    nv_mov32i      61, 64

tile_lp:
    nv_mov         52, 44
    nv_mov         53, 45
    nv_ld_e128     40, 46, 0
    rept 8 m:0
        nv_ld_e32  (32 + m), 52, 0
        if m < 7
            nv_iadd_cc 52, 52, 58
            nv_iadd_x  53, 53, NV_RZ
        end if
    end rept
    nv_sts128      55, 0, 40
    rept 8 m:0
        nv_sts32   54, (m * 64), (32 + m)
    end rept
    nv_bar_sync    0

    nv_lds128      32, 56, 0
    nv_lds128      36, 57, 0
    rept 8 p:0
        emit_sg4x8_kstep (p * 2),     32, 48
        emit_sg4x8_kstep (p * 2 + 1), 48, 32
    end rept

    nv_bar_sync    0
    nv_iadd_cc     44, 44, 61
    nv_iadd_x      45, 45, NV_RZ
    nv_iadd_cc     46, 46, 58
    nv_iadd_x      47, 47, NV_RZ
    nv_iadd_imm    59, 59, 16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 59, 60
    nv_bra_p       NV_P0, 0, tile_lp

    nv_s2r         48, NV_SR_TIDX
    nv_s2r         49, NV_SR_TIDY
    nv_shl_imm     62, 49, 4
    nv_iadd        62, 62, 48
    nv_lop_and_imm 48, 62, 7
    nv_shr_u32_imm 49, 62, 3
    nv_s2r         50, NV_SR_CTAIDY
    nv_shl_imm     50, 50, 7
    nv_shl_imm     49, 49, 2
    nv_iadd        50, 50, 49
    nv_s2r         51, NV_SR_CTAIDX
    nv_shl_imm     51, 51, 6
    nv_shl_imm     48, 48, 2
    nv_iadd        51, 51, 48
    nv_imad        61, 50, 60, 51
    nv_shl_imm     52, 61, 2
    nv_shr_u32_imm 53, 61, 30
    nv_ldc64       44, 0, 0x0010
    nv_iadd_cc     44, 44, 52
    nv_iadd_x      45, 45, 53
    nv_shl_imm     58, 60, 2
    emit_sg4x8_store_row 3, 2, 1, 6, 19, 18, 17, 22
    nv_iadd_cc     44, 44, 58
    nv_iadd_x      45, 45, NV_RZ
    emit_sg4x8_store_row 10, 7, 0, 4, 26, 23, 16, 20
    nv_iadd_cc     44, 44, 58
    nv_iadd_x      45, 45, NV_RZ
    emit_sg4x8_store_row 5, 11, 8, 9, 21, 27, 24, 25
    nv_iadd_cc     44, 44, 58
    nv_iadd_x      45, 45, NV_RZ
    emit_sg4x8_store_row 14, 12, 15, 13, 30, 28, 31, 29
    nv_membar_gl
    nv_exit
end macro

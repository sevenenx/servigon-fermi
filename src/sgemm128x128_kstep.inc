; =============================================================================
; sgemm128x128_kstep.inc - Zero-c-Conflict K-Step & Store for 128x128x16 (512T)
; Perfect 4-bank bijection {3,2,1,6; 10,7,0,4; 15,11,8,9; 14,12,5,13} (+16 hi):
;   ALL 32 FFMAs satisfy bank(c) != bank(a) AND bank(c) != bank(b)!
; =============================================================================

macro emit_sg128_kstep k, ca, na
    nv_lds128 40, 57, (k * 512 + 128)
    nv_ffma 3,  (ca + 0), 36, 3              ; c[0][0]
    nv_ffma 7,  (ca + 1), 37, 7              ; c[1][1]
    nv_ffma 8,  (ca + 2), 38, 8              ; c[2][2]
    nv_ffma 13, (ca + 3), 39, 13             ; c[3][3]
    nv_ffma 2,  (ca + 0), 37, 2              ; c[0][1]
    nv_ffma 0,  (ca + 1), 38, 0              ; c[1][2]
    nv_ffma 9,  (ca + 2), 39, 9              ; c[2][3]
    nv_ffma 14, (ca + 3), 36, 14             ; c[3][0]
    if k < 15
        nv_lds128 na, 56, ((k + 1) * 528)
    end if
    if k = 4
        nv_ld_e128_p NV_P0, 0, 52, 58, 0     ; spread A prefetch into mid-loop!
    end if
    nv_ffma 1,  (ca + 0), 38, 1              ; c[0][2]
    nv_ffma 4,  (ca + 1), 39, 4              ; c[1][3]
    nv_ffma 15, (ca + 2), 36, 15             ; c[2][0] (bk3 -> 0 conflict!)
    nv_ffma 12, (ca + 3), 37, 12             ; c[3][1]
    nv_ffma 6,  (ca + 0), 39, 6              ; c[0][3]
    nv_ffma 10, (ca + 1), 36, 10             ; c[1][0]
    nv_ffma 11, (ca + 2), 37, 11             ; c[2][1]
    nv_ffma 5,  (ca + 3), 38, 5              ; c[3][2] (bk1 -> 0 conflict!)
    if k < 15
        nv_lds128 36, 57, ((k + 1) * 512)
    end if
    if k = 0
        nv_ld_e128_p NV_P0, 0, 44, 60, 0     ; spread B prefetch at k=0!
    end if
    nv_ffma 19, (ca + 0), 40, 19
    nv_ffma 23, (ca + 1), 41, 23
    nv_ffma 24, (ca + 2), 42, 24
    nv_ffma 29, (ca + 3), 43, 29
    nv_ffma 18, (ca + 0), 41, 18
    nv_ffma 16, (ca + 1), 42, 16
    nv_ffma 25, (ca + 2), 43, 25
    nv_ffma 30, (ca + 3), 40, 30
    nv_ffma 17, (ca + 0), 42, 17
    nv_ffma 20, (ca + 1), 43, 20
    nv_ffma 31, (ca + 2), 40, 31
    nv_ffma 28, (ca + 3), 41, 28
    nv_ffma 22, (ca + 0), 43, 22
    nv_ffma 26, (ca + 1), 40, 26
    nv_ffma 27, (ca + 2), 41, 27
    nv_ffma 21, (ca + 3), 42, 21
end macro

macro emit_sg128_store_row r0, r1, r2, r3, s0, s1, s2, s3
    nv_st_e32  58, 0,   r0
    nv_st_e32  58, 4,   r1
    nv_st_e32  58, 8,   r2
    nv_st_e32  58, 12,  r3
    nv_st_e32  58, 128, s0
    nv_st_e32  58, 132, s1
    nv_st_e32  58, 136, s2
    nv_st_e32  58, 140, s3
end macro

macro emit_sg128_epilogue
    nv_s2r         32, NV_SR_TIDX
    nv_s2r         33, NV_SR_TIDY
    nv_shl_imm     34, 33, 4
    nv_iadd        34, 34, 32
    nv_lop_and_imm 32, 34, 7
    nv_shr_u32_imm 33, 34, 3
    nv_lop_and_imm 33, 33, 31
    nv_shr_u32_imm 38, 34, 8
    nv_shl_imm     38, 38, 6
    nv_s2r         36, NV_SR_CTAIDY
    nv_shl_imm     36, 36, 7
    nv_shl_imm     33, 33, 2
    nv_iadd        36, 36, 33
    nv_s2r         37, NV_SR_CTAIDX
    nv_shl_imm     37, 37, 7
    nv_shl_imm     32, 32, 2
    nv_iadd        37, 37, 38
    nv_iadd        37, 37, 32
    nv_ldc32       35, 0, 0x0018
    nv_imad        38, 36, 35, 37
    nv_shl_imm     40, 38, 2
    nv_shr_u32_imm 41, 38, 30
    nv_ldc64       58, 0, 0x0010
    nv_iadd_cc     58, 58, 40
    nv_iadd_x      59, 59, 41
    nv_shl_imm     39, 35, 2
    emit_sg128_store_row 3, 2, 1, 6, 19, 18, 17, 22
    nv_iadd_cc     58, 58, 39
    nv_iadd_x      59, 59, NV_RZ
    emit_sg128_store_row 10, 7, 0, 4, 26, 23, 16, 20
    nv_iadd_cc     58, 58, 39
    nv_iadd_x      59, 59, NV_RZ
    emit_sg128_store_row 15, 11, 8, 9, 31, 27, 24, 25
    nv_iadd_cc     58, 58, 39
    nv_iadd_x      59, 59, NV_RZ
    emit_sg128_store_row 14, 12, 5, 13, 30, 28, 21, 29
    nv_membar_gl
    nv_exit
end macro

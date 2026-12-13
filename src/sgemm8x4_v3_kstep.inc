; =============================================================================
; sgemm8x4_v3_kstep.inc - 189-GFLOPS Reg-Double-Buffered K-Step & Store Macros
; =============================================================================

macro emit_sgv3_kstep k, ca, na
    nv_lds128 40, 57, (k * 256 + 128)
    nv_ffma 3,  (ca + 0), 36, 3
    nv_ffma 7,  (ca + 1), 37, 7
    nv_ffma 8,  (ca + 2), 38, 8
    nv_ffma 13, (ca + 3), 39, 13
    nv_ffma 2,  (ca + 0), 37, 2
    nv_ffma 0,  (ca + 1), 38, 0
    nv_ffma 9,  (ca + 2), 39, 9
    nv_ffma 14, (ca + 3), 36, 14
    if k < 7
        nv_lds128 na, 56, ((k + 1) * 528)
    end if
    nv_ffma 1,  (ca + 0), 38, 1
    nv_ffma 4,  (ca + 1), 39, 4
    nv_ffma 5,  (ca + 2), 36, 5
    nv_ffma 12, (ca + 3), 37, 12
    nv_ffma 6,  (ca + 0), 39, 6
    nv_ffma 10, (ca + 1), 36, 10
    nv_ffma 11, (ca + 2), 37, 11
    nv_ffma 15, (ca + 3), 38, 15
    if k < 7
        nv_lds128 36, 57, ((k + 1) * 256)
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
    nv_ffma 21, (ca + 2), 40, 21
    nv_ffma 28, (ca + 3), 41, 28
    nv_ffma 22, (ca + 0), 43, 22
    nv_ffma 26, (ca + 1), 40, 26
    nv_ffma 27, (ca + 2), 41, 27
    nv_ffma 31, (ca + 3), 42, 31
end macro

macro emit_sgv3_store_row r0, r1, r2, r3, s0, s1, s2, s3
    nv_st_e32  54, 0,   r0
    nv_st_e32  54, 4,   r1
    nv_st_e32  54, 8,   r2
    nv_st_e32  54, 12,  r3
    nv_st_e32  54, 128, s0
    nv_st_e32  54, 132, s1
    nv_st_e32  54, 136, s2
    nv_st_e32  54, 140, s3
end macro

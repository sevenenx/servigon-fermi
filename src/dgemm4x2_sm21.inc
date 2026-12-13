; =============================================================================
; dgemm4x2_sm21.inc - Double-Buffered 4x2 (8-Acc) 64x32x8 FP64 DGEMM (sm_21)
;   Block=(16,16,1)=256T, Grid=(N/32,N/64,1), Shared=16384B (2x8K, 2 blks/SM!),
;   GPR=60, 8 FP64 accumulators (r0..15), 2.67 DFMAs/LDS.128, 1 BAR.SYNC/tile!
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32, multiple of 64)
; =============================================================================

macro emit_dg4x2_kstep k, ca0, ca1, cb, na0, na1, nb
    nv_dfma 0,  (ca0 + 0), (cb + 0), 0       ; c[0][0]
    nv_dfma 6,  (ca0 + 2), (cb + 2), 6       ; c[1][1]
    if k < 7
        nv_lds128 na0, 52, ((k + 1) * 528)
    end if
    nv_dfma 2,  (ca0 + 0), (cb + 2), 2       ; c[0][1]
    nv_dfma 4,  (ca0 + 2), (cb + 0), 4       ; c[1][0]
    if k < 7
        nv_lds128 na1, 52, ((k + 1) * 528 + 16)
    end if
    nv_dfma 8,  (ca1 + 0), (cb + 0), 8       ; c[2][0]
    nv_dfma 14, (ca1 + 2), (cb + 2), 14      ; c[3][1]
    if k < 7
        nv_lds128 nb,  53, ((k + 1) * 256)
    end if
    nv_dfma 10, (ca1 + 0), (cb + 2), 10      ; c[2][1]
    nv_dfma 12, (ca1 + 2), (cb + 0), 12      ; c[3][0]
end macro

macro emit_dgemm4x2_sm21
    local tile_lp, tile_done
    rept 16 i:0
        nv_mov32i i, 0                       ; r0..15 = 8 FP64 accumulators (4x2)
    end rept
    nv_s2r         40, NV_SR_TIDX            ; tx (0..15)
    nv_s2r         41, NV_SR_TIDY            ; ty (0..15)
    nv_shl_imm     42, 41, 4
    nv_iadd        42, 42, 40                ; tid (0..255)
    nv_ldc32       43, 0, 0x0018             ; N

    ; Load A (64x8 doubles = 256 pairs of f64): a_row = tid>>2 (0..63), a_k2 = (tid&3)*2 (0,2,4,6)
    nv_shr_u32_imm 44, 42, 2                 ; a_row (0..63)
    nv_lop_and_imm 45, 42, 3
    nv_shl_imm     45, 45, 1                 ; a_k2 (0,2,4,6)
    ; As[k][row]: 528B stride (64*8 + 16B pad), Bs[k][col]: 256B stride @ +0x1080
    nv_mov32i      46, 528
    nv_shl_imm     47, 44, 3                 ; a_row * 8
    nv_imad        54, 45, 46, 47            ; r54 = s_as_st (buf 0)

    ; Load B (8x32 doubles = 256 singles? No! 256 doubles -> 1 LD.E.64 per thread!)
    ; b_k = tid>>5 (0..7), b_col = tid&31 (0..31) -> 100% coalesced LD.E.64!
    nv_shr_u32_imm 46, 42, 5                 ; b_k (0..7)
    nv_lop_and_imm 47, 42, 31                ; b_col (0..31)
    nv_shl_imm     55, 46, 8                 ; b_k * 256
    nv_shl_imm     48, 47, 3                 ; b_col * 8
    nv_iadd        55, 55, 48
    nv_iadd_imm    55, 55, 0x1080            ; r55 = s_bs_st (buf 0)

    ; LDS offsets: ty*32 (4 doubles per thread!), 0x1080 + tx*16 (2 doubles per thread!)
    nv_shl_imm     52, 41, 5                 ; r52 = s_as_ld = ty * 32 (buf 0)
    nv_shl_imm     53, 40, 4
    nv_iadd_imm    53, 53, 0x1080            ; r53 = s_bs_ld = 0x1080 + tx*16 (buf 0)

    ; r48:49 = &A[cta_row + a_row, a_k2] (16B aligned LD.E.128)
    nv_s2r         40, NV_SR_CTAIDY
    nv_shl_imm     40, 40, 6                 ; cta_row = ctaid.y * 64
    nv_iadd        40, 40, 44
    nv_imad        40, 40, 43, 45
    nv_shl_imm     44, 40, 3
    nv_shr_u32_imm 45, 40, 29
    nv_ldc64       48, 0, 0x0000
    nv_iadd_cc     48, 48, 44
    nv_iadd_x      49, 49, 45

    ; r50:51 = &B[b_k, cta_col + b_col] (8B aligned LD.E.64)
    nv_s2r         40, NV_SR_CTAIDX
    nv_shl_imm     40, 40, 5                 ; cta_col = ctaid.x * 32
    nv_iadd        40, 40, 47
    nv_imad        40, 46, 43, 40
    nv_shl_imm     44, 40, 3
    nv_shr_u32_imm 45, 40, 29
    nv_ldc64       50, 0, 0x0008
    nv_iadd_cc     50, 50, 44
    nv_iadd_x      51, 51, 45

    ; Prologue: load Tile 0 into buf 0, advance pointers by K=8, set store -> buf 1
    nv_ld_e128     40, 48, 0                 ; A (2 doubles -> r40..43)
    nv_ld_e64      44, 50, 0                 ; B (1 double  -> r44..45)
    nv_mov32i      56, 64                    ; A stride = 8 * 8B
    nv_ldc32       57, 0, 0x0018
    nv_shl_imm     57, 57, 6                 ; B stride = 8 * N * 8B
    nv_iadd_cc     48, 48, 56
    nv_iadd_x      49, 49, NV_RZ
    nv_iadd_cc     50, 50, 57
    nv_iadd_x      51, 51, NV_RZ
    nv_sts64       54, 0,   40
    nv_sts64       54, 528, 42
    nv_sts64       55, 0,   44
    nv_lop_xor_imm 54, 54, 0x2000
    nv_lop_xor_imm 55, 55, 0x2000
    nv_mov32i      58, 8                     ; r58 = k_next
    nv_ldc32       59, 0, 0x0018             ; r59 = N
    nv_bar_sync    0

tile_lp:
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 58, 59
    nv_ld_e128_p   NV_P0, 0, 40, 48, 0       ; async prefetch next A
    nv_ld_e64_p    NV_P0, 0, 44, 50, 0       ; async prefetch next B
    nv_lds128      16, 52, 0
    nv_lds128      20, 52, 16
    nv_lds128      24, 53, 0

    rept 4 p:0
        emit_dg4x2_kstep (p * 2),     16, 20, 24, 28, 32, 36
        emit_dg4x2_kstep (p * 2 + 1), 28, 32, 36, 16, 20, 24
    end rept

    nv_bra_p       NV_P0, 1, tile_done
    nv_sts64       54, 0,   40
    nv_sts64       54, 528, 42
    nv_sts64       55, 0,   44
    nv_lop_xor_imm 52, 52, 0x2000
    nv_lop_xor_imm 53, 53, 0x2000
    nv_lop_xor_imm 54, 54, 0x2000
    nv_lop_xor_imm 55, 55, 0x2000
    nv_iadd_cc     48, 48, 56
    nv_iadd_x      49, 49, NV_RZ
    nv_iadd_cc     50, 50, 57
    nv_iadd_x      51, 51, NV_RZ
    nv_iadd_imm    58, 58, 8
    nv_bar_sync    0
    nv_bra         tile_lp

tile_done:
    nv_s2r         40, NV_SR_TIDX
    nv_s2r         41, NV_SR_TIDY
    nv_s2r         42, NV_SR_CTAIDY
    nv_shl_imm     42, 42, 6                 ; cta_row
    nv_shl_imm     41, 41, 2                 ; ty * 4
    nv_iadd        42, 42, 41
    nv_s2r         43, NV_SR_CTAIDX
    nv_shl_imm     43, 43, 5                 ; cta_col
    nv_shl_imm     40, 40, 1                 ; tx * 2
    nv_iadd        43, 43, 40
    nv_imad        44, 42, 59, 43
    nv_shl_imm     45, 44, 3
    nv_shr_u32_imm 46, 44, 29
    nv_ldc64       48, 0, 0x0010
    nv_iadd_cc     48, 48, 45
    nv_iadd_x      49, 49, 46
    nv_shl_imm     56, 59, 3                 ; row stride = N * 8
    nv_st_e128     48, 0, 0                  ; row 0: c00, c01
    nv_iadd_cc     48, 48, 56
    nv_iadd_x      49, 49, NV_RZ
    nv_st_e128     48, 0, 4                  ; row 1: c10, c11
    nv_iadd_cc     48, 48, 56
    nv_iadd_x      49, 49, NV_RZ
    nv_st_e128     48, 0, 8                  ; row 2: c20, c21
    nv_iadd_cc     48, 48, 56
    nv_iadd_x      49, 49, NV_RZ
    nv_st_e128     48, 0, 12                 ; row 3: c30, c31
    nv_membar_gl
    nv_exit
end macro

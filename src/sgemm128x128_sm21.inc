; =============================================================================
; sgemm128x128_sm21.inc - Ultra-Lean Double-Buffered 128x128x16 FP32 SGEMM
;   Block=(16,32,1)=512T, Grid=(N/128,N/128,1), Shared=37376B (< 48 KiB),
;   GPR=63 (0 spills!), 2 x coalesced LD.E.128 (A & B) staggered at k=0 & k=4,
;   pre-cached (s_as_st0, s_bs_st0) in smem @ 0x8200 loaded in 1 LDS.64!
; =============================================================================
include 'sgemm128x128_kstep.inc'

macro emit_sgemm128x128_sm21
    local tile_lp, tile_done
    rept 32 i:0
        nv_mov32i i, 0
    end rept
    nv_s2r         32, NV_SR_TIDX            ; tx (0..15)
    nv_s2r         33, NV_SR_TIDY            ; ty (0..31)
    nv_shl_imm     34, 33, 4
    nv_iadd        34, 34, 32                ; r34 = tid (0..511)
    nv_ldc32       35, 0, 0x0018             ; r35 = N

    ; Zero-conflict warp-swizzled LDS offsets: half=tid>>8, wx=tid&7, wy=(tid>>3)&31
    nv_shr_u32_imm 56, 34, 3
    nv_lop_and_imm 56, 56, 31
    nv_shl_imm     56, 56, 4                 ; r56 = s_as_ld (buf 0)
    nv_lop_and_imm 57, 34, 7
    nv_shl_imm     57, 57, 4
    nv_shr_u32_imm 36, 34, 8
    nv_shl_imm     36, 36, 8
    nv_iadd        57, 57, 36
    nv_iadd_imm    57, 57, 0x2100            ; r57 = s_bs_ld (buf 0)

    ; A load (1 x LD.E.128): a_row = tid >> 2 (0..127), a_k4 = (tid & 3) * 4
    nv_shr_u32_imm 36, 34, 2                 ; a_row (0..127)
    nv_lop_and_imm 37, 34, 3
    nv_shl_imm     37, 37, 2                 ; a_k4 (0,4,8,12)
    nv_mov32i      40, 528
    nv_shl_imm     41, 36, 2
    nv_imad        40, 37, 40, 41            ; r40 = s_as_st0 = a_k4*528 + a_row*4

    ; B load (1 x LD.E.128): b_k = tid >> 5 (0..15), b_col4 = (tid & 31) * 4
    nv_shr_u32_imm 38, 34, 5                 ; b_k (0..15)
    nv_lop_and_imm 39, 34, 31
    nv_shl_imm     39, 39, 2                 ; b_col4 (0..124)
    nv_shl_imm     41, 38, 9                 ; b_k * 512
    nv_shl_imm     42, 39, 2                 ; b_col4 * 4
    nv_iadd        41, 41, 42
    nv_iadd_imm    41, 41, 0x2100            ; r41 = s_bs_st0

    ; Cache (s_as_st0, s_bs_st0) ONCE in smem @ 0x8200 + tid*8 (4 KiB)!
    nv_shl_imm     42, 34, 3
    nv_iadd_imm    42, 42, 0x8200
    nv_sts64       42, 0, 40                 ; smem[0x8200 + tid*8] = {s_as_st0, s_bs_st0}

    ; r58:59 = &A[cta_row + a_row, a_k4] (16B aligned for LD.E.128!)
    nv_s2r         42, NV_SR_CTAIDY
    nv_shl_imm     42, 42, 7
    nv_iadd        42, 42, 36
    nv_imad        42, 42, 35, 37
    nv_shl_imm     36, 42, 2
    nv_shr_u32_imm 37, 42, 30
    nv_ldc64       58, 0, 0x0000
    nv_iadd_cc     58, 58, 36
    nv_iadd_x      59, 59, 37

    ; r60:61 = &B[b_k, cta_col + b_col4] (16B aligned for LD.E.128!)
    nv_s2r         42, NV_SR_CTAIDX
    nv_shl_imm     42, 42, 7
    nv_iadd        42, 42, 39
    nv_imad        42, 38, 35, 42
    nv_shl_imm     36, 42, 2
    nv_shr_u32_imm 37, 42, 30
    nv_ldc64       60, 0, 0x0008
    nv_iadd_cc     60, 60, 36
    nv_iadd_x      61, 61, 37

    ; Prologue: load Tile 0 -> buf 0, advance pointers by K=16
    nv_ld_e128     44, 60, 0                 ; B
    nv_ld_e128     52, 58, 0                 ; A
    nv_mov32i      38, 64
    nv_shl_imm     39, 35, 6
    nv_iadd_cc     58, 58, 38
    nv_iadd_x      59, 59, NV_RZ
    nv_iadd_cc     60, 60, 39
    nv_iadd_x      61, 61, NV_RZ
    nv_sts128      41, 0,    44
    nv_sts32       40, 0,    52
    nv_sts32       40, 528,  53
    nv_sts32       40, 1056, 54
    nv_sts32       40, 1584, 55
    nv_mov32i      62, 16                    ; r62 = k_next
    nv_bar_sync    0

tile_lp:
    nv_ldc32       32, 0, 0x0018
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 62, 32
    nv_lds128      32, 56, 0
    nv_lds128      36, 57, 0
    rept 8 p:0
        emit_sg128_kstep (p * 2),     32, 48
        emit_sg128_kstep (p * 2 + 1), 48, 32
    end rept

    nv_bra_p       NV_P0, 1, tile_done
    ; Ultra-lean tile switch: 1 LDS.64 for {s_as_st0, s_bs_st0} + delta +-0x4100!
    nv_s2r         32, NV_SR_TIDX
    nv_s2r         33, NV_SR_TIDY
    nv_shl_imm     33, 33, 4
    nv_iadd        32, 33, 32
    nv_shl_imm     32, 32, 3
    nv_lds64       34, 32, 0x8200            ; r34=s_as_st0, r35=s_bs_st0
    nv_lop_and_imm 38, 62, 16
    nv_isetp_u32   NV_CMP_EQ, NV_P1, NV_PT, 38, NV_RZ
    nv_mov32i      38, 0x4100                ; st_buf_off (0x4100 or 0)
    nv_mov32i_p    NV_P1, 0, 38, 0
    nv_mov32i      39, 0x4100                ; ld_delta (+0x4100 or -0x4100)
    nv_mov32i_p    NV_P1, 0, 39, 0xFFFFBF00
    nv_iadd        34, 34, 38
    nv_iadd        35, 35, 38
    nv_sts128      35, 0,    44
    nv_sts32       34, 0,    52
    nv_sts32       34, 528,  53
    nv_sts32       34, 1056, 54
    nv_sts32       34, 1584, 55
    nv_iadd        56, 56, 39
    nv_iadd        57, 57, 39
    nv_mov32i      38, 64
    nv_ldc32       37, 0, 0x0018
    nv_shl_imm     37, 37, 6
    nv_iadd_cc     58, 58, 38
    nv_iadd_x      59, 59, NV_RZ
    nv_iadd_cc     60, 60, 37
    nv_iadd_x      61, 61, NV_RZ
    nv_iadd_imm    62, 62, 16
    nv_bar_sync    0
    nv_bra         tile_lp

tile_done:
    emit_sg128_epilogue
end macro

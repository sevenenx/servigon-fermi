; =============================================================================
; dgemm2x2_sm21.inc - Double-Buffered 2x2 Register-Blocked FP64 DGEMM (sm_21)
;   Block=(16,16,1)=256T, Grid=(N/32,N/32,1), Shared=16384B (2x 0x2000B), GPR=48
;   Features: LD.E.128 + STS.128 + LDS.128 (2 doubles/insn!), reg double-buffer
;   (r8..15 <-> r16..23), 4 independent DFMA accumulators, 1 BAR.SYNC/tile, ST.E.128.
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32, multiple of 32)
; =============================================================================
macro emit_dgemm2x2_kstep k, ca, cb, na, nb
    nv_dfma 0, (ca + 0), (cb + 0), 0         ; c00 += a0 * b0
    if k < 15
        nv_lds128 na, 44, ((k + 1) * 256)
    end if
    nv_dfma 6, (ca + 2), (cb + 2), 6         ; c11 += a1 * b1
    if k < 15
        nv_lds128 nb, 45, ((k + 1) * 256)
    end if
    nv_dfma 2, (ca + 0), (cb + 2), 2         ; c01 += a0 * b1
    nv_dfma 4, (ca + 2), (cb + 0), 4         ; c10 += a1 * b0
end macro

macro emit_dgemm2x2_sm21
    local tile_lp, tile_done
    rept 8 i:0
        nv_mov32i i, 0                       ; r0:1=c00, r2:3=c01, r4:5=c10, r6:7=c11
    end rept
    nv_s2r         24, NV_SR_TIDX            ; r24 = tx (0..15)
    nv_s2r         25, NV_SR_TIDY            ; r25 = ty (0..15)
    nv_ldc32       26, 0, 0x0018             ; r26 = N
    nv_s2r         27, NV_SR_CTAIDY
    nv_shl_imm     27, 27, 5                 ; r27 = cta_row = ctaid.y * 32
    nv_s2r         28, NV_SR_CTAIDX
    nv_shl_imm     28, 28, 5                 ; r28 = cta_col = ctaid.x * 32

    ; tid = ty*16 + tx -> a_row = tid>>3 (0..31), a_k2 = (tid&7)*2 (0,2..14)
    nv_shl_imm     44, 25, 4
    nv_iadd        44, 44, 24                ; r44 = tid
    nv_shr_u32_imm 45, 44, 3                 ; r45 = a_row (0..31)
    nv_lop_and_imm 46, 44, 7
    nv_shl_imm     46, 46, 1                 ; r46 = a_k2 (0,2..14)

    ; Shared offsets: As[k][row] 256B/k (0x0000..0x0FFF), Bs[k][col] 256B/k (0x1000..0x1FFF)
    nv_shl_imm     29, 46, 8                 ; a_k2 * 256
    nv_shl_imm     47, 45, 3                 ; a_row * 8
    nv_iadd        29, 29, 47                ; r29 = s_as_st
    nv_shl_imm     30, 25, 8                 ; ty * 256
    nv_shl_imm     47, 24, 4                 ; tx * 16 (2 doubles)
    nv_iadd        30, 30, 47
    nv_iadd_imm    30, 30, 0x1000            ; r30 = s_bs_st
    nv_shl_imm     31, 25, 4                 ; r31 = s_as_ld = ty * 16
    nv_iadd_imm    42, 47, 0x1000            ; r42 = s_bs_ld = 0x1000 + tx * 16

    ; r32:r33 = &A[cta_row + a_row, a_k2] (16B aligned for LD.E.128)
    nv_iadd        44, 27, 45
    nv_imad        44, 44, 26, 46
    nv_shl_imm     45, 44, 3
    nv_shr_u32_imm 46, 44, 29
    nv_ldc64       32, 0, 0x0000
    nv_iadd_cc     32, 32, 45
    nv_iadd_x      33, 33, 46

    ; r34:r35 = &B[ty, cta_col + tx*2] (16B aligned for LD.E.128)
    nv_shl_imm     44, 24, 1
    nv_iadd        44, 28, 44
    nv_imad        44, 25, 26, 44
    nv_shl_imm     45, 44, 3
    nv_shr_u32_imm 46, 44, 29
    nv_ldc64       34, 0, 0x0008
    nv_iadd_cc     34, 34, 45
    nv_iadd_x      35, 35, 46

    nv_shl_imm     40, 26, 7                 ; r40 = stride_B = 16 * N * 8
    nv_mov32i      41, 128                   ; r41 = stride_A = 16 * 8
    nv_mov32i      43, 0                     ; r43 = cur_buf (0 or 0x2000)
    nv_mov32i      47, 16                    ; r47 = next k_base

    ; Prologue: load Tile 0 (r36..39=A 2xf64, r48..51=B 2xf64)
    nv_ld_e128     36, 32, 0
    nv_ld_e128     48, 34, 0
    nv_iadd_cc     32, 32, 41
    nv_iadd_x      33, 33, NV_RZ
    nv_iadd_cc     34, 34, 40
    nv_iadd_x      35, 35, NV_RZ
    nv_sts64       29, 0,   36
    nv_sts64       29, 256, 38
    nv_sts128      30, 0,   48
    nv_bar_sync    0

tile_lp:
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 47, 26
    nv_ld_e128_p   NV_P0, 0, 36, 32, 0       ; async prefetch next A into r36..39
    nv_ld_e128_p   NV_P0, 0, 48, 34, 0       ; async prefetch next B into r48..51
    nv_iadd        44, 43, 31                ; r44 = cur_buf + s_as_ld
    nv_iadd        45, 43, 42                ; r45 = cur_buf + s_bs_ld
    nv_lds128      8,  44, 0
    nv_lds128      12, 45, 0

    rept 8 p:0
        emit_dgemm2x2_kstep (p * 2),     8,  12, 16, 20
        emit_dgemm2x2_kstep (p * 2 + 1), 16, 20, 8,  12
    end rept

    nv_bra_p       NV_P0, 1, tile_done
    nv_lop_xor_imm 43, 43, 0x2000            ; flip cur_buf 0 <-> 0x2000
    nv_iadd_cc     32, 32, 41
    nv_iadd_x      33, 33, NV_RZ
    nv_iadd_cc     34, 34, 40
    nv_iadd_x      35, 35, NV_RZ
    nv_iadd_imm    47, 47, 16
    nv_iadd        44, 43, 29
    nv_iadd        45, 43, 30
    nv_sts64       44, 0,   36
    nv_sts64       44, 256, 38
    nv_sts128      45, 0,   48
    nv_bar_sync    0
    nv_bra         tile_lp

tile_done:
    ; Store 2x2 FP64 tile via 2 ST.E.128 to C[cta_row+ty*2, cta_col+tx*2]
    nv_shl_imm     44, 25, 1
    nv_iadd        44, 27, 44                ; row0
    nv_shl_imm     45, 24, 1
    nv_iadd        45, 28, 45                ; col0
    nv_imad        44, 44, 26, 45
    nv_shl_imm     45, 44, 3
    nv_shr_u32_imm 46, 44, 29
    nv_ldc64       32, 0, 0x0010
    nv_iadd_cc     32, 32, 45
    nv_iadd_x      33, 33, 46
    nv_shl_imm     40, 26, 3                 ; row stride = N * 8
    nv_st_e128     32, 0, 0                  ; c00, c01
    nv_iadd_cc     32, 32, 40
    nv_iadd_x      33, 33, NV_RZ
    nv_st_e128     32, 0, 4                  ; c10, c11
    nv_membar_gl
    nv_exit
end macro

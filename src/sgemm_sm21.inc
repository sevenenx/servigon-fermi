; =============================================================================
; sgemm_sm21.inc - Shared-Memory Tiled 16x16 FP32 SGEMM (sm_21 SASS, N%16==0)
;   Block=(16,16,1), Grid=(N/16,N/16,1), Shared=2048B (As[16][16], Bs[16][16])
;   CB0[0x00]=A_ptr, [0x08]=B_ptr, [0x10]=C_ptr, [0x18]=N (u32)
;   Inner k=0..15 fully unrolled (48 back-to-back LDS + FFMA, zero bank conflicts)
; =============================================================================
macro emit_sgemm_sm21
    local tile_lp
    nv_s2r         0, NV_SR_TIDX             ; r0 = tx (0..15)
    nv_s2r         1, NV_SR_TIDY             ; r1 = ty (0..15)
    nv_ldc32       2, 0, 0x0018              ; r2 = N
    nv_s2r         3, NV_SR_CTAIDY
    nv_shl_imm     3, 3, 4
    nv_iadd        3, 3, 1                   ; r3 = row = ctaid.y*16 + ty
    nv_s2r         4, NV_SR_CTAIDX
    nv_shl_imm     4, 4, 4
    nv_iadd        4, 4, 0                   ; r4 = col = ctaid.x*16 + tx
    nv_mov32i      5, 0                      ; r5 = acc (0.0f)

    ; Shared-memory indices: r6=(ty*16+tx)*4, r7=ty*64, r8=tx*4
    nv_shl_imm     6, 1, 4
    nv_iadd        6, 6, 0
    nv_shl_imm     6, 6, 2
    nv_shl_imm     7, 1, 6
    nv_shl_imm     8, 0, 2

    ; r10:r11 = &A[row, tx] = A_ptr + (row*N + tx)*4
    nv_imad        18, 3, 2, 0
    nv_shl_imm     19, 18, 2
    nv_shr_u32_imm 20, 18, 30
    nv_ldc64       10, 0, 0x0000
    nv_iadd_cc     10, 10, 19
    nv_iadd_x      11, 11, 20

    ; r12:r13 = &B[ty, col] = B_ptr + (ty*N + col)*4
    nv_imad        18, 1, 2, 4
    nv_shl_imm     19, 18, 2
    nv_shr_u32_imm 20, 18, 30
    nv_ldc64       12, 0, 0x0008
    nv_iadd_cc     12, 12, 19
    nv_iadd_x      13, 13, 20

    nv_shl_imm     14, 2, 6                  ; r14 = stride_B = 16*N*4
    nv_mov32i      15, 64                    ; r15 = stride_A = 16*4
    nv_mov32i      16, 0                     ; r16 = tile k_base

tile_lp:
    nv_ld_e32      18, 10, 0                 ; A[row, k_base + tx]
    nv_ld_e32      19, 12, 0                 ; B[k_base + ty, col]
    nv_sts32       6, 0x000, 18              ; As[ty][tx]
    nv_sts32       6, 0x400, 19              ; Bs[ty][tx]
    nv_bar_sync    0

    ; 16x unrolled FMA inner product across tile
    rept 16 k:0
        nv_lds32   18, 7, (k * 4)            ; As[ty][k]
        nv_lds32   19, 8, (0x400 + k * 64)   ; Bs[k][tx]
        nv_ffma    5, 18, 19, 5              ; acc += As * Bs
    end rept

    nv_bar_sync    0
    nv_iadd_cc     10, 10, 15                ; A_ptr += 64
    nv_iadd_x      11, 11, NV_RZ
    nv_iadd_cc     12, 12, 14                ; B_ptr += 16*N*4
    nv_iadd_x      13, 13, NV_RZ
    nv_iadd_imm    16, 16, 16                ; k_base += 16
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 16, 2
    nv_bra_p       NV_P0, 0, tile_lp

    ; Store C[row, col] = acc
    nv_imad        18, 3, 2, 4
    nv_shl_imm     19, 18, 2
    nv_shr_u32_imm 20, 18, 30
    nv_ldc64       22, 0, 0x0010
    nv_iadd_cc     22, 22, 19
    nv_iadd_x      23, 23, 20
    nv_st_e32      22, 0, 5
    nv_membar_gl
    nv_exit
end macro

; =============================================================================
; conv2d_3x3_sm21.asm - 100% Branchless Halo-Tiled 2D 3x3 Conv + Bias + ReLU
;   Zero divergent BRA before BAR.SYNC (100% predicated sm_21 execution!).
;   Block=(16,16,1)=256T, Grid=(W/16,H/16,1), Shared=1296B (18x18 f32), GPR=32
;   CB0[0x00]=In_ptr, [0x08]=Out_ptr, [0x10]=W, [0x14]=H, [0x18]=bias(f32),
;      [0x1C]=relu_flag(0/1), [0x20..0x40]=9x f32 kernel weights w[0..8]
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

; Branchless predicated halo-tile element load: if guard_pred && gx<W && gy<H
; loads In[gy*W+gx] else 0.0f, then writes shared[r_idx] when guard_pred is true!
macro emit_conv_load r_idx, guard_pred
    nv_mov32i      10, 3641
    nv_imad        11, r_idx, 10, NV_RZ
    nv_shr_u32_imm 11, 11, 16                ; r11 = dy = idx / 18 (0..17)
    nv_mov32i      10, 18
    nv_imad        12, 11, 10, NV_RZ
    nv_mov32i      10, -1
    nv_imad        12, 12, 10, r_idx         ; r12 = dx = idx % 18 (0..17)
    nv_iadd        13, 22, 12                ; r13 = gx = cta_x - 1 + dx
    nv_iadd        14, 23, 11                ; r14 = gy = cta_y - 1 + dy
    ; Combine (guard_pred && gx < W && gy < H) completely branchlessly into P1!
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 13, 20
    nv_mov32i_p    NV_P0, 1, 14, 0x7FFFFFFF  ; if !(gx < W): force gy OOB
    if guard_pred <> NV_PT
        nv_mov32i_p guard_pred, 1, 14, 0x7FFFFFFF
    end if
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 14, 21
    nv_mov32i      15, 0                     ; default zero-pad 0.0f
    nv_imad        10, 14, 20, 13
    nv_shl_imm     16, 10, 2
    nv_shr_u32_imm 17, 10, 30
    nv_iadd_cc     16, 24, 16                ; even-aligned r16:r17 = &In[gy,gx]
    nv_iadd_x      17, 25, 17
    nv_ld_e32_p    NV_P1, 0, 15, 16, 0       ; predicated load (ZERO branch!)
    nv_shl_imm     10, r_idx, 2
    nv_sts32_p     guard_pred, 0, 10, 0, 15  ; predicated store (ZERO branch!)
end macro

conv2d_3x3_entry:
    nv_s2r         0,  NV_SR_TIDX            ; r0 = tx (0..15)
    nv_s2r         1,  NV_SR_TIDY            ; r1 = ty (0..15)
    nv_s2r         2,  NV_SR_CTAIDX
    nv_s2r         3,  NV_SR_CTAIDY
    nv_ldc32       20, 0, 0x0010             ; r20 = W
    nv_ldc32       21, 0, 0x0014             ; r21 = H
    nv_ldc64       24, 0, 0x0000             ; r24:25 = In_ptr
    nv_shl_imm     22, 2, 4
    nv_shl_imm     23, 3, 4
    nv_mov32i      19, 0xFFFFFFFF            ; -1 in exact 32-bit two's complement
    nv_iadd        22, 22, 19                ; r22 = cta_x - 1
    nv_iadd        23, 23, 19                ; r23 = cta_y - 1

    ; Phase 1: all 256 threads load tile[0..255]
    nv_shl_imm     4,  1, 4
    nv_iadd        4,  4, 0                  ; r4 = tid (0..255)
    emit_conv_load 4,  NV_PT

    ; Phase 2: threads 0..67 load remaining halo tile[256..323] (ZERO branch!)
    nv_mov32i      5,  68
    nv_isetp_u32   NV_CMP_LT, NV_P2, NV_PT, 4, 5
    nv_iadd_imm    5,  4, 256
    emit_conv_load 5,  NV_P2
    nv_bar_sync    0

    ; Shared base of 3x3 window top-left = (ty * 18 + tx) * 4
    nv_mov32i      6,  18
    nv_imad        6,  1, 6, 0
    nv_shl_imm     6,  6, 2                  ; r6 = s_base

    ; 9-tap unrolled 3x3 convolution starting from bias CB0[0x18]
    nv_ldc32       7,  0, 0x0018
    rept 3 ky:0
        rept 3 kx:0
            nv_lds32 8, 6, ((ky * 18 + kx) * 4)
            nv_ldc32 9, 0, (0x0020 + (ky * 3 + kx) * 4)
            nv_ffma  7, 8, 9, 7
        end rept
    end rept

    ; Branchless optional fused ReLU when CB0[0x1C] != 0
    nv_ldc32       8,  0, 0x001C
    nv_isetp_u32   NV_CMP_NE, NV_P0, NV_PT, 8, NV_RZ
    nv_fmax_p      NV_P0, 0, 7, 7, NV_RZ

    ; Store Out[(cta_y + ty)*W + (cta_x + tx)] (predicated bounds check)
    nv_shl_imm     2,  2, 4
    nv_iadd        2,  2, 0                  ; out_x
    nv_shl_imm     3,  3, 4
    nv_iadd        3,  3, 1                  ; out_y
    nv_isetp_u32   NV_CMP_LT, NV_P0, NV_PT, 2, 20
    nv_mov32i_p    NV_P0, 1, 3, 0x7FFFFFFF
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 3, 21
    nv_imad        10, 3, 20, 2
    nv_shl_imm     11, 10, 2
    nv_shr_u32_imm 12, 10, 30
    nv_ldc64       26, 0, 0x0008             ; Out_ptr
    nv_iadd_cc     26, 26, 11
    nv_iadd_x      27, 27, 12
    nv_st_e32_p    NV_P1, 0, 26, 0, 7
    nv_membar_gl
    nv_exit

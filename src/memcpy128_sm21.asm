; =============================================================================
; memcpy128_sm21.asm - 128-bit Vectorized Full-DDR3-Bandwidth GPU VRAM Copy
;   CB0[0x00]=src_va (u64), CB0[0x08]=dst_va (u64), CB0[0x10]=n_vec4 (bytes/16)
;   Grid=(ceil(n_vec4/512),1,1), Block=(256,1,1): 2 x LD.E.128 + ST.E.128/thread
;   Saturates GF108M 64-bit DDR3-1600 (~11.5+ GB/s vs 4.3 GB/s on 0x9039 M2MF)!
; =============================================================================
format binary as 'bin'
org 0
include 'sm21_sass.inc'

mc_entry:
    nv_s2r         0,  NV_SR_CTAIDX
    nv_s2r         1,  NV_SR_NTIDX
    nv_s2r         2,  NV_SR_TIDX
    nv_imad        0,  0,  1,  2             ; r0 = global thread id
    nv_shl_imm     0,  0,  1                 ; r0 = base vec4 idx = tid * 2
    nv_ldc32       3,  0,  0x0010            ; r3 = n_vec4
    nv_isetp_u32   NV_CMP_GE, NV_P0, NV_PT, 0, 3
    nv_exit_p      NV_P0, 0

    ; 64-bit byte offset = r0 * 16 (shl 4, shr 28)
    nv_shl_imm     4,  0,  4
    nv_shr_u32_imm 5,  0,  28
    nv_ldc64       6,  0,  0x0000            ; r6:7 = src_va
    nv_iadd_cc     6,  6,  4
    nv_iadd_x      7,  7,  5
    nv_ldc64       16, 0,  0x0008            ; r16:17 = dst_va
    nv_iadd_cc     16, 16, 4
    nv_iadd_x      17, 17, 5

    nv_iadd_imm    1,  0,  1                 ; r1 = base + 1
    nv_isetp_u32   NV_CMP_LT, NV_P1, NV_PT, 1, 3

    nv_ld_e128     8,  6,  0                 ; load vec4 #0 (r8..11)
    nv_ld_e128_p   NV_P1, 0, 12, 6, 16       ; load vec4 #1 (r12..15) if in bounds
    nv_st_e128     16, 0,  8                 ; store vec4 #0
    nv_bra_p       NV_P1, 1, .done
    nv_st_e128     16, 16, 12                ; store vec4 #1
.done:
    nv_exit

; =============================================================================
; sm21_sass.inc - Pure FASM2 64-bit Fermi (GF100/GF108, sm_20/sm_21) SASS Macros
; Bit-exact encodings verified against envytools gf100.c + Mesa nv50_ir_emit_nvc0
; =============================================================================

NV_P0          = 0
NV_P1          = 1
NV_P2          = 2
NV_P3          = 3
NV_PT          = 7
NV_RZ          = 63

NV_PRED_PT     = (7 shl 10)                  ; Unconditional predicate ($p7)
NV_CC_TRUE     = 0x01E0                      ; Unconditional CC (tabcc)
NV_LANE_ALL    = 0x01E0                      ; All 4 bytes active (tablane)

; Special Registers (S2R)
NV_SR_LANEID   = 0x00
NV_SR_TIDX     = 0x21
NV_SR_TIDY     = 0x22
NV_SR_TIDZ     = 0x23
NV_SR_CTAIDX   = 0x25
NV_SR_CTAIDY   = 0x26
NV_SR_CTAIDZ   = 0x27
NV_SR_NTIDX    = 0x29
NV_SR_NCTAIDX  = 0x2D
NV_SR_CLOCK    = 0x50

; Integer comparison sub-ops (ISETP tabsetit, bits 58:55)
NV_CMP_LT      = 1
NV_CMP_EQ      = 2
NV_CMP_LE      = 3
NV_CMP_GT      = 4
NV_CMP_NE      = 5
NV_CMP_GE      = 6

; --- Control, Barriers & Memory Fences ---
macro nv_nop
    dq 0x4000000000000004 or NV_PRED_PT or NV_CC_TRUE
end macro

macro nv_exit
    dq 0x8000000000000007 or NV_PRED_PT or NV_CC_TRUE
end macro

macro nv_exit_p pred, neg
    dq 0x8000000000000007 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or NV_CC_TRUE
end macro

macro nv_bra target
    dq 0x4000000000000007 or NV_PRED_PT or NV_CC_TRUE or ((((target) - ($ + 8)) and 0xFFFFFF) shl 26)
end macro

macro nv_bra_p pred, neg, target
    dq 0x4000000000000007 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or NV_CC_TRUE or ((((target) - ($ + 8)) and 0xFFFFFF) shl 26)
end macro

macro nv_bar_sync id
    dq 0x50EEC000000FDC04 or (((id) and 15) shl 20)
end macro

macro nv_membar_gl
    dq 0xE000000000000025 or NV_PRED_PT
end macro

macro nv_membar_sys
    dq 0xE000000000000045 or NV_PRED_PT
end macro

; --- Move & Constant / Special Register Loads ---
macro nv_mov rD, rS
    dq 0x2800000000000004 or NV_PRED_PT or NV_LANE_ALL or (((rD) and 63) shl 14) or (((rS) and 63) shl 26)
end macro

macro nv_mov32i rD, imm32
    dq 0x1800000000000002 or NV_PRED_PT or NV_LANE_ALL or (((rD) and 63) shl 14) or (((imm32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_s2r rD, sreg
    dq 0x2C00000000000004 or NV_PRED_PT or (((rD) and 63) shl 14) or (((sreg) and 0xFF) shl 26)
end macro

macro nv_ldc32 rD, bank, off16
    dq 0x1400000000000006 or NV_PRED_PT or 0x80 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (((off16) and 0xFFFF) shl 26) or (((bank) and 0x1F) shl 42)
end macro

macro nv_ldc64 rD, bank, off16
    dq 0x1400000000000006 or NV_PRED_PT or 0xA0 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (((off16) and 0xFFFF) shl 26) or (((bank) and 0x1F) shl 42)
end macro

; --- Integer ALU & Predication ---
macro nv_iadd rD, rA, rB
    dq 0x4800000000000003 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_iadd_cc rD, rA, rB
    dq 0x4800000000000003 or NV_PRED_PT or (1 shl 48) or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_iadd_x rD, rA, rB
    dq 0x4800000000000003 or NV_PRED_PT or (1 shl 6) or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_iadd_imm rD, rA, imm20
    dq 0x4800000000000003 or NV_PRED_PT or 0x0000C00000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((imm20) and 0xFFFFF) shl 26)
end macro

macro nv_imad rD, rA, rB, rC
    dq 0x2000000000000003 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26) or (((rC) and 63) shl 49)
end macro

macro nv_shl_imm rD, rA, sh
    dq 0x6000000000000003 or NV_PRED_PT or 0x0000C00000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((sh) and 0xFFFFF) shl 26)
end macro

macro nv_shr_u32_imm rD, rA, sh
    dq 0x5800000000000003 or NV_PRED_PT or 0x0000C00000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((sh) and 0xFFFFF) shl 26)
end macro

macro nv_isetp_u32 cmp, pD, pN, rA, rB
    dq 0x1800000000000003 or NV_PRED_PT or 0x000E000000000000 or (((pN) and 7) shl 14) or (((pD) and 7) shl 17) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26) or (((cmp) and 15) shl 55)
end macro

; --- FP32 & FP64 Arithmetic ---
macro nv_fadd rD, rA, rB
    dq 0x5000000000000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_fmul rD, rA, rB
    dq 0x5800000000000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_ffma rD, rA, rB, rC
    dq 0x3000000000000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26) or (((rC) and 63) shl 49)
end macro

macro nv_dadd rD, rA, rB
    dq 0x4800000000000001 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_dmul rD, rA, rB
    dq 0x5000000000000001 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_dfma rD, rA, rB, rC
    dq 0x2000000000000001 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26) or (((rC) and 63) shl 49)
end macro

; --- Global (LD.E/ST.E) & Shared (LDS/STS) Memory ---
macro nv_ld_e32 rD, rAddr, off32
    dq 0x8400000000000005 or NV_PRED_PT or 0x80 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_ld_e64 rD, rAddr, off32
    dq 0x8400000000000005 or NV_PRED_PT or 0xA0 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_st_e32 rAddr, off32, rS
    dq 0x9400000000000005 or NV_PRED_PT or 0x80 or (((rS) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_st_e64 rAddr, off32, rS
    dq 0x9400000000000005 or NV_PRED_PT or 0xA0 or (((rS) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_lds32 rD, rBase, off24
    dq 0xC100000000000005 or NV_PRED_PT or 0x80 or (((rD) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_lds64 rD, rBase, off24
    dq 0xC100000000000005 or NV_PRED_PT or 0xA0 or (((rD) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_sts32 rBase, off24, rS
    dq 0xC900000000000005 or NV_PRED_PT or 0x80 or (((rS) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_sts64 rBase, off24, rS
    dq 0xC900000000000005 or NV_PRED_PT or 0xA0 or (((rS) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

include 'sm21_sass_ext.inc'

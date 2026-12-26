; =============================================================================
; sm21_sass_ext.inc - Extended Fermi (GF108 sm_21) 128-bit Vector, AI & Pred Ops
; Bit-exact encodings verified against envytools/envydis/gf100.c (tabldstt,
; tabminmax, tablogop, tabm MUFU). Included automatically by sm21_sass.inc.
; =============================================================================

; --- 128-bit Vector Global & Shared Memory (4-reg aligned DSTQ/SRCQ, 16B align) ---
macro nv_ld_e128 rD, rAddr, off32
    dq 0x8400000000000005 or NV_PRED_PT or 0xC0 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_ld_e128_p pred, neg, rD, rAddr, off32
    dq 0x8400000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0xC0 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_st_e128 rAddr, off32, rS
    dq 0x9400000000000005 or NV_PRED_PT or 0xC0 or (((rS) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_lds128 rD, rBase, off24
    dq 0xC100000000000005 or NV_PRED_PT or 0xC0 or (((rD) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_sts128 rBase, off24, rS
    dq 0xC900000000000005 or NV_PRED_PT or 0xC0 or (((rS) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

; --- Predicated 32-bit/64-bit Memory & ALU (Branchless Bounds & Reduction) ---
macro nv_ld_e32_p pred, neg, rD, rAddr, off32
    dq 0x8400000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0x80 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_st_e32_p pred, neg, rAddr, off32, rS
    dq 0x9400000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0x80 or (((rS) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_ld_e64_p pred, neg, rD, rAddr, off32
    dq 0x8400000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0xA0 or (((rD) and 63) shl 14) or (((rAddr) and 63) shl 20) or (((off32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_sts32_p pred, neg, rBase, off24, rS
    dq 0xC900000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0x80 or (((rS) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_lds32_p pred, neg, rD, rBase, off24
    dq 0xC100000000000005 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0x80 or (((rD) and 63) shl 14) or (((rBase) and 63) shl 20) or (((off24) and 0xFFFFFF) shl 26)
end macro

macro nv_fadd_p pred, neg, rD, rA, rB
    dq 0x5000000000000000 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_mov32i_p pred, neg, rD, imm32
    dq 0x1800000000000002 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or NV_LANE_ALL or (((rD) and 63) shl 14) or (((imm32) and 0xFFFFFFFF) shl 26)
end macro

macro nv_fmax_p pred, neg, rD, rA, rB
    dq 0x0800000000000000 or (((pred) and 7) shl 10) or (((neg) and 1) shl 13) or 0x001E000000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

; --- FP32 Min/Max (ReLU / Clamp) & Special Function Unit (MUFU) ---
macro nv_fmin rD, rA, rB
    dq 0x0800000000000000 or NV_PRED_PT or 0x000E000000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_fmax rD, rA, rB
    dq 0x0800000000000000 or NV_PRED_PT or 0x001E000000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_mufu_ex2 rD, rA
    dq 0xC800000008000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20)
end macro

macro nv_mufu_rcp rD, rA
    dq 0xC800000010000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20)
end macro

macro nv_mufu_rsqrt rD, rA
    dq 0xC800000014000000 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20)
end macro

; --- Bitwise Logical Ops (LOP.AND / LOP.OR / LOP.XOR) ---
macro nv_lop_and rD, rA, rB
    dq 0x6800000000000003 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_lop_and_imm rD, rA, imm20
    dq 0x6800000000000003 or NV_PRED_PT or 0x0000C00000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((imm20) and 0xFFFFF) shl 26)
end macro

macro nv_lop_or rD, rA, rB
    dq 0x6800000000000043 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_lop_xor rD, rA, rB
    dq 0x6800000000000083 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_lop_xor_imm rD, rA, imm20
    dq 0x6800000000000083 or NV_PRED_PT or 0x0000C00000000000 or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((imm20) and 0xFFFFF) shl 26)
end macro

; --- 3D Graphics Shader Attribute I/O & Hardware Interpolation (0x9197) ---
; Bit-exact from Mesa nv50_ir_emit_nvc0.cpp (emitVFETCH, emitEXPORT, emitINTERP)
macro nv_ald128 rD, off10
    dq 0x0600000000000006 or NV_PRED_PT or 0x60 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (NV_RZ shl 26) or (((off10) and 0x3FF) shl 32)
end macro

macro nv_ast128 off10, rS
    dq 0x0A00000000000006 or NV_PRED_PT or 0x60 or (NV_RZ shl 20) or (((rS) and 63) shl 26) or (((off10) and 0x3FF) shl 32) or (NV_RZ shl 49)
end macro

macro nv_ipa_pass rD, off10
    dq 0xC000000000000000 or NV_PRED_PT or 0x00 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (NV_RZ shl 26) or (((off10) and 0x3FF) shl 32) or (NV_RZ shl 49)
end macro

macro nv_ipa_mul rD, off10, rW
    dq 0xC000000000000000 or NV_PRED_PT or 0x40 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (((rW) and 63) shl 26) or (((off10) and 0x3FF) shl 32) or (NV_RZ shl 49)
end macro

macro nv_ipa_flat rD, off10
    dq 0xC000000000000000 or NV_PRED_PT or 0x80 or (((rD) and 63) shl 14) or (NV_RZ shl 20) or (NV_RZ shl 26) or (((off10) and 0x3FF) shl 32) or (NV_RZ shl 49)
end macro

; --- FP32 Subtract / Negate / Range Reduction (RRO.EX2) & 2D Hardware TEX ---
macro nv_fadd_sat rD, rA, rB
    dq 0x5000000000000020 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_fsub rD, rA, rB
    dq 0x5000000000000100 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (((rB) and 63) shl 26)
end macro

macro nv_fneg rD, rA
    dq 0x5000000000000200 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 20) or (NV_RZ shl 26)
end macro

macro nv_preex2 rD, rA
    dq 0x6000000000000020 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rA) and 63) shl 26)
end macro

; TEX.P.LZ.2D rD[4], rUV[2], t[tic], s[tsc], mask=0xF (rD 4-reg aligned, rUV 2-reg)
macro nv_tex2d rD, rUV, tic_slot, tsc_slot
    dq 0x8213C00000000106 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rUV) and 63) shl 20) or (NV_RZ shl 26) or (((tic_slot) and 0xFF) shl 32) or (((tsc_slot) and 0x1F) shl 40)
end macro

; --- Signed 32-bit Int <-> FP32 Conversion (Video YUV / IDCT Clamp) ---
macro nv_i2f_s32 rD, rS
    dq 0x1800000001200204 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rS) and 63) shl 26)
end macro

macro nv_f2i_s32 rD, rS
    dq 0x1406000001200084 or NV_PRED_PT or (((rD) and 63) shl 14) or (((rS) and 63) shl 26)
end macro

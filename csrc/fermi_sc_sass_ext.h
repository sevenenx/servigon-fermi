/* fermi_sc_sass_ext.h - GF108M (sm_21) CFG (SSY/PBK/BRA/BRK/KIL), Int, UBO, Cube/Shadow */
#ifndef FERMI_SC_SASS_EXT_H
#define FERMI_SC_SASS_EXT_H

#include "fermi_sc_sass.h"

/* 24-bit signed PC-relative byte offset field for BRA / SSY / PBK */
static inline uint64_t fsc_rel(int32_t byte_off) {
    uint32_t u = (uint32_t)byte_off;
    return (((uint64_t)(u & 0x3FU)) << 26) | (((uint64_t)((u >> 6) & 0x3FFFFU)) << 32);
}

/* Warp Sync, Branches, Loop Break/Continue, Barriers & Fragment Discard */
static inline uint64_t fsc_bar_sync(uint32_t id) { return 0x50EEC000000FDC04ULL | ((uint64_t)(id & 15U) << 20); }
static inline uint64_t fsc_membar_gl(void) { return 0xE000000000000025ULL | FSC_PT; }
static inline uint64_t fsc_membar_sys(void) { return 0xE000000000000045ULL | FSC_PT; }
static inline uint64_t fsc_lds32(uint32_t d, uint32_t base, uint32_t off) {
    return 0xC100000000000085ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(base & 63U) << 20) | ((uint64_t)(off & 0xFFFFFFU) << 26);
}
static inline uint64_t fsc_sts32(uint32_t base, uint32_t off, uint32_t s) {
    return 0xC900000000000085ULL | FSC_PT | ((uint64_t)(s & 63U) << 14) | ((uint64_t)(base & 63U) << 20) | ((uint64_t)(off & 0xFFFFFFU) << 26);
}
static inline uint64_t fsc_nop(void) { return 0x40000000000001E4ULL | FSC_PT; }
static inline uint64_t fsc_nop_s(void) { return 0x40000000000001F4ULL | FSC_PT; }
static inline uint64_t fsc_bra(int32_t rel) { return 0x4000000000000007ULL | FSC_PT | FSC_CC | fsc_rel(rel); }
static inline uint64_t fsc_bra_p(uint32_t p, int neg, int32_t rel) {
    return 0x4000000000000007ULL | ((uint64_t)(p & 7U) << 10) | (neg ? (1ULL << 13) : 0ULL) | FSC_CC | fsc_rel(rel);
}
static inline uint64_t fsc_ssy(int32_t rel) { return 0x6000000000000007ULL | fsc_rel(rel); }
static inline uint64_t fsc_pbk(int32_t rel) { return 0x6800000000000007ULL | fsc_rel(rel); }
static inline uint64_t fsc_brk(void) { return 0xA800000000000007ULL | FSC_PT | FSC_CC; }
static inline uint64_t fsc_brk_p(uint32_t p, int neg) {
    return 0xA800000000000007ULL | ((uint64_t)(p & 7U) << 10) | (neg ? (1ULL << 13) : 0ULL) | FSC_CC;
}
static inline uint64_t fsc_kil(void) { return 0x9800000000000007ULL | FSC_PT | FSC_CC; }
static inline uint64_t fsc_kil_p(uint32_t p, int neg) {
    return 0x9800000000000007ULL | ((uint64_t)(p & 7U) << 10) | (neg ? (1ULL << 13) : 0ULL) | FSC_CC;
}

/* Patch target of an emitted BRA / SSY / PBK at insns[from_idx] -> to_idx */
static inline void fsc_patch_rel(uint64_t *insns, size_t from_idx, size_t to_idx) {
    int32_t rel = ((int32_t)to_idx - ((int32_t)from_idx + 1)) * 8;
    insns[from_idx] = (insns[from_idx] & ~0x0003FFFFFC000000ULL) | fsc_rel(rel);
}

/* Quad Derivatives (dFdx / dFdy) via NVC0 QUADOP */
static inline uint64_t fsc_dfdx(uint32_t d, uint32_t s) {
    return 0x4800009900000300ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(s & 63U) << 20) | ((uint64_t)(s & 63U) << 26);
}
static inline uint64_t fsc_dfdy(uint32_t d, uint32_t s) {
    return 0x480000A500000340ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(s & 63U) << 20) | ((uint64_t)(s & 63U) << 26);
}

/* Integer <-> Float Conversion, Bitwise LOP (0=AND, 1=OR, 2=XOR), Banked UBO LDC */
static inline uint64_t fsc_i2f_s32(uint32_t d, uint32_t s) {
    return 0x1800000001200204ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(s & 63U) << 26);
}
static inline uint64_t fsc_f2i_s32(uint32_t d, uint32_t s) {
    return 0x1406000001200084ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(s & 63U) << 26);
}
static inline uint64_t fsc_lop(uint32_t d, uint32_t a, uint32_t b, uint32_t sub) {
    return 0x6800000000000003ULL | FSC_PT | ((uint64_t)(sub & 3U) << 6) | ((uint64_t)(d & 63U) << 14) | ((uint64_t)(a & 63U) << 20) | ((uint64_t)(b & 63U) << 26);
}
static inline uint64_t fsc_ldc32_bank(uint32_t d, uint32_t bank, uint32_t off) {
    return 0x1400000000000086ULL | FSC_PT | ((uint64_t)(d & 63U) << 14) | (FSC_RZ << 20)
         | ((uint64_t)(off & 0xFFFFU) << 26) | ((uint64_t)(bank & 0xFU) << 42);
}

/* Hardware Mipmapped 2D, Cubemap & Shadow Compare Texture Ops */
static inline uint64_t fsc_tex2d_lod(uint32_t d4, uint32_t uv2, uint32_t tic, uint32_t tsc) {
    return 0x8013C00000000106ULL | FSC_PT | ((uint64_t)(d4 & 63U) << 14) | ((uint64_t)(uv2 & 63U) << 20)
         | (FSC_RZ << 26) | ((uint64_t)(tic & 0xFFU) << 32) | ((uint64_t)(tsc & 0x1FU) << 40);
}
static inline uint64_t fsc_tex2d_txl(uint32_t d4, uint32_t uv2, uint32_t rlod, uint32_t tic, uint32_t tsc) {
    return 0x8613C00000000106ULL | FSC_PT | ((uint64_t)(d4 & 63U) << 14) | ((uint64_t)(uv2 & 63U) << 20)
         | ((uint64_t)(rlod & 63U) << 26) | ((uint64_t)(tic & 0xFFU) << 32) | ((uint64_t)(tsc & 0x1FU) << 40);
}
static inline uint64_t fsc_texcube(uint32_t d4, uint32_t dir4, uint32_t tic, uint32_t tsc) {
    return 0x8233C00000000106ULL | FSC_PT | ((uint64_t)(d4 & 63U) << 14) | ((uint64_t)(dir4 & 63U) << 20)
         | (FSC_RZ << 26) | ((uint64_t)(tic & 0xFFU) << 32) | ((uint64_t)(tsc & 0x1FU) << 40);
}
static inline uint64_t fsc_tex2d_shadow(uint32_t d4, uint32_t uv2, uint32_t rz, uint32_t tic, uint32_t tsc) {
    return 0x8313C00000000106ULL | FSC_PT | ((uint64_t)(d4 & 63U) << 14) | ((uint64_t)(uv2 & 63U) << 20)
         | ((uint64_t)(rz & 63U) << 26) | ((uint64_t)(tic & 0xFFU) << 32) | ((uint64_t)(tsc & 0x1FU) << 40);
}

/* Multi-RT (MRT) SPHv2 Fragment Shader Header (bitmask 0x1..0xF -> RT0..RT3!) */
static inline void fsc_write_sph_fp_mrt(uint32_t sph[20], uint32_t n_vary, uint32_t mrt_mask) {
    fsc_write_sph_fp(sph, n_vary);
    if (mrt_mask > 1U) sph[0] |= 0x4000U; /* SPHv2 MultipleRenderTargets */
    uint32_t om = 0;
    for (uint32_t rt = 0; rt < 4U; rt++)
        if (mrt_mask & (1U << rt)) om |= (0xFU << (rt * 4U));
    sph[18] = om ? om : 0x0000000FU;
}

#endif

/* fermi_sc_sass.h - Bit-Exact GF108M (sm_21) 64-bit SASS & 0x9197 SPHv2 Encoder */
#ifndef FERMI_SC_SASS_H
#define FERMI_SC_SASS_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define FSC_PT  (7ULL << 10)
#define FSC_CC  0x1E0ULL
#define FSC_RZ  63ULL

/* Float bit-cast helper */
static inline uint32_t fsc_f2u(float v) { uint32_t u; memcpy(&u, &v, 4); return u; }

/* Control & Moves */
static inline uint64_t fsc_exit(void) { return 0x8000000000000007ULL | FSC_PT | FSC_CC; }
static inline uint64_t fsc_exit_p(uint32_t p) { return 0x8000000000000007ULL | ((uint64_t)(p & 7) << 10) | FSC_CC; }
static inline uint64_t fsc_mov(uint32_t d, uint32_t s) { return 0x2800000000000004ULL | FSC_PT | FSC_CC | ((uint64_t)(d & 63) << 14) | ((uint64_t)(s & 63) << 26); }
static inline uint64_t fsc_mov32i(uint32_t d, uint32_t im) { return 0x1800000000000002ULL | FSC_PT | FSC_CC | ((uint64_t)(d & 63) << 14) | ((uint64_t)im << 26); }
static inline uint64_t fsc_s2r(uint32_t d, uint32_t sr) { return 0x2C00000000000004ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(sr & 0xFF) << 26); }
static inline uint64_t fsc_ldc32(uint32_t d, uint32_t off) { return 0x1400000000000086ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | ((uint64_t)(off & 0xFFFF) << 26); }
static inline uint64_t fsc_ldc64(uint32_t d, uint32_t off) { return 0x14000000000000A6ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | ((uint64_t)(off & 0xFFFF) << 26); }

/* Integer ALU & Global Memory */
static inline uint64_t fsc_iadd(uint32_t d, uint32_t a, uint32_t b) { return 0x4800000000000003ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_iadd_cc(uint32_t d, uint32_t a, uint32_t b) { return 0x4801000000000003ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_iadd_x(uint32_t d, uint32_t a, uint32_t b) { return 0x4800000000000043ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_imad(uint32_t d, uint32_t a, uint32_t b, uint32_t c) { return 0x2000000000000003ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26) | ((uint64_t)(c & 63) << 49); }
static inline uint64_t fsc_shl(uint32_t d, uint32_t a, uint32_t s) { return 0x6000C00000000003ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(s & 0xFFFFF) << 26); }
static inline uint64_t fsc_shr(uint32_t d, uint32_t a, uint32_t s) { return 0x5800C00000000003ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(s & 0xFFFFF) << 26); }
static inline uint64_t fsc_ld32(uint32_t d, uint32_t a) { return 0x8400000000000085ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20); }
static inline uint64_t fsc_st32(uint32_t a, uint32_t s) { return 0x9400000000000085ULL | FSC_PT | ((uint64_t)(s & 63) << 14) | ((uint64_t)(a & 63) << 20); }

/* FP32 ALU, Comparisons, Predicated Select & SFU */
static inline uint64_t fsc_fadd(uint32_t d, uint32_t a, uint32_t b) { return 0x5000000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_fsub(uint32_t d, uint32_t a, uint32_t b) { return 0x5000000000000100ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_fneg(uint32_t d, uint32_t a) { return 0x5000000000000200ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | (FSC_RZ << 26); }
static inline uint64_t fsc_fabs(uint32_t d, uint32_t a) { return 0x5000000000000080ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | (FSC_RZ << 26); }
static inline uint64_t fsc_fmul(uint32_t d, uint32_t a, uint32_t b) { return 0x5800000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_ffma(uint32_t d, uint32_t a, uint32_t b, uint32_t c) { return 0x3000000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26) | ((uint64_t)(c & 63) << 49); }
static inline uint64_t fsc_fmin(uint32_t d, uint32_t a, uint32_t b) { return 0x080E000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_fmax(uint32_t d, uint32_t a, uint32_t b) { return 0x081E000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }

/* MUFU sub: 0=COS, 1=SIN, 2=EX2, 3=LG2, 4=RCP, 5=RSQRT */
static inline uint64_t fsc_mufu(uint32_t d, uint32_t a, uint32_t sub) { return 0xC800000000000000ULL | FSC_PT | ((uint64_t)(sub & 7) << 26) | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20); }
static inline uint64_t fsc_presin(uint32_t d, uint32_t a) { return 0x6000000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 26); }
static inline uint64_t fsc_preex2(uint32_t d, uint32_t a) { return 0x6000000000000020ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 26); }
static inline uint64_t fsc_floor(uint32_t d, uint32_t a) { return 0x1002000001200084ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 26); }

/* Predicates & Select (cmp: 1=LT, 2=EQ, 3=LE, 4=GT, 5=NE, 6=GE) */
static inline uint64_t fsc_isetp(uint32_t cmp, uint32_t pd, uint32_t a, uint32_t b) { return 0x180E00000001C003ULL | FSC_PT | ((uint64_t)(cmp & 15) << 55) | ((uint64_t)(pd & 7) << 17) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_fsetp(uint32_t cmp, uint32_t pd, uint32_t a, uint32_t b) { return 0x200E00000001C000ULL | FSC_PT | ((uint64_t)(cmp & 15) << 55) | ((uint64_t)(pd & 7) << 17) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26); }
static inline uint64_t fsc_selp(uint32_t d, uint32_t a, uint32_t b, uint32_t ps) { return 0x2000000000000004ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | ((uint64_t)(a & 63) << 20) | ((uint64_t)(b & 63) << 26) | ((uint64_t)(ps & 7) << 49); }

/* 0x9197 Graphics Attribute I/O, Interpolation & Hardware 2D Texture */
static inline uint64_t fsc_ald32(uint32_t d, uint32_t off) { return 0x0600000000000006ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | (FSC_RZ << 26) | ((uint64_t)(off & 0x3FF) << 32); }
static inline uint64_t fsc_ald128(uint32_t d, uint32_t off) { return 0x0600000000000066ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | (FSC_RZ << 26) | ((uint64_t)(off & 0x3FF) << 32); }
static inline uint64_t fsc_ast32(uint32_t off, uint32_t s) { return 0x0A00000000000006ULL | FSC_PT | (FSC_RZ << 20) | ((uint64_t)(s & 63) << 26) | ((uint64_t)(off & 0x3FF) << 32) | (FSC_RZ << 49); }
static inline uint64_t fsc_ast128(uint32_t off, uint32_t s) { return 0x0A00000000000066ULL | FSC_PT | (FSC_RZ << 20) | ((uint64_t)(s & 63) << 26) | ((uint64_t)(off & 0x3FF) << 32) | (FSC_RZ << 49); }
static inline uint64_t fsc_ipa_pass(uint32_t d, uint32_t off) { return 0xC000000000000000ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | (FSC_RZ << 26) | ((uint64_t)(off & 0x3FF) << 32) | (FSC_RZ << 49); }
static inline uint64_t fsc_ipa_mul(uint32_t d, uint32_t off, uint32_t rw) { return 0xC000000000000040ULL | FSC_PT | ((uint64_t)(d & 63) << 14) | (FSC_RZ << 20) | ((uint64_t)(rw & 63) << 26) | ((uint64_t)(off & 0x3FF) << 32) | (FSC_RZ << 49); }
static inline uint64_t fsc_tex2d(uint32_t d4, uint32_t uv2, uint32_t tic, uint32_t tsc) { return 0x8213C00000000106ULL | FSC_PT | ((uint64_t)(d4 & 63) << 14) | ((uint64_t)(uv2 & 63) << 20) | (FSC_RZ << 26) | ((uint64_t)(tic & 0xFF) << 32) | ((uint64_t)(tsc & 0x1F) << 40); }

/* 80-byte GF100/GF108 SPHv2 Graphics Shader Headers */
static inline void fsc_write_sph_vp(uint32_t sph[20], uint32_t n_attr_vecs, uint32_t n_vary_vecs) {
    memset(sph, 0, 80);
    sph[0] = 0x00020461U;                                           /* VP_B stage */
    uint32_t in_fl = (n_attr_vecs > 4U ? 4U : n_attr_vecs) * 4U;
    sph[6] = (in_fl == 16U) ? 0x0000FFFFU : ((1U << in_fl) - 1U);   /* a[0x80..] */
    sph[10] |= (3U << 30);                                          /* INSTANCE_ID + VERTEX_ID */
    /* Always export gl_Position a[0x70..0x7C] (bits 12..15 of sph[13]) + varyings a[0x80..] */
    uint32_t nv = (n_vary_vecs > 4U) ? 4U : n_vary_vecs;
    uint32_t out_mask = 0xFU << 12;                                 /* a[0x70..0x7C] */
    if (nv > 0) out_mask |= ((1U << (nv * 4U)) - 1U) << 16;         /* a[0x80..0xBC] */
    sph[13] = out_mask;
}

static inline void fsc_write_sph_fp(uint32_t sph[20], uint32_t n_vary_vecs) {
    memset(sph, 0, 80);
    sph[0] = 0x00021462U;                                           /* FP stage */
    sph[5] = 0x80000000U;                                           /* FRAG_COORD.w */
    uint32_t nv = (n_vary_vecs > 4U) ? 4U : n_vary_vecs;
    uint32_t interp = 0;
    for (uint32_t i = 0; i < nv * 4U; i++) interp |= (2U << (i * 2U)); /* PERSPECTIVE */
    sph[6] = interp;
    sph[18] = 0x0000000FU;                                          /* RT0 RGBA */
}

#endif

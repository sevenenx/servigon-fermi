/* libfermi_tex_adv.c - GF108M Hardware Block-Linear DXT1/DXT5, Mipmaps, Cubemaps & RT/Shadow TIC */
#include "fermi_adv.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define SUBCH_3D      1U
#define SUBCH_M2MF    2U
#define VA_TIC        0x20180000ULL
#define VA_TSC        0x20190000ULL

static uint64_t g_bl_cursor = FERMI_VA_TILED_POOL;

static inline void _inc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (1U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}
static inline void _noninc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (3U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}
static inline uint32_t _align(uint32_t v, uint32_t a) { return (v + a - 1U) & ~(a - 1U); }

uint32_t fermi_adv_tile_mode(uint32_t rows) {
    return rows > 64U ? 0x40U : (rows > 32U ? 0x30U : (rows > 16U ? 0x20U : (rows > 8U ? 0x10U : 0x00U)));
}
static uint32_t _tile_y(uint32_t tm) { return 8U << ((tm >> 4) & 7U); }

void fermi_bl_reset(void) { g_bl_cursor = FERMI_VA_TILED_POOL; }

uint64_t fermi_bl_alloc(size_t bytes) {
    size_t sz = (bytes + 65535ULL) & ~65535ULL;
    if (sz == 0) sz = 65536ULL;
    if (g_bl_cursor + sz > FERMI_VA_TILED_POOL + FERMI_TILED_POOL_SZ) g_bl_cursor = FERMI_VA_TILED_POOL;
    uint64_t va = g_bl_cursor; g_bl_cursor += sz; return va;
}

static void _m2mf_inline(uint32_t *pb, uint32_t *n, uint64_t va, const uint32_t *w, uint32_t cnt) {
    _inc(pb, n, SUBCH_M2MF, 0x0238, 2); pb[(*n)++] = (uint32_t)(va >> 32); pb[(*n)++] = (uint32_t)va;
    _inc(pb, n, SUBCH_M2MF, 0x031C, 2); pb[(*n)++] = cnt * 4U; pb[(*n)++] = 1U;
    _inc(pb, n, SUBCH_M2MF, 0x0300, 1); pb[(*n)++] = 0x00100111U;
    _noninc(pb, n, SUBCH_M2MF, 0x0304, cnt);
    for (uint32_t i = 0; i < cnt; i++) pb[(*n)++] = w[i];
}

static int _m2mf_swizzle(fermi_ctx_t *ctx, uint64_t src_lin, uint32_t src_pitch,
                         uint64_t dst_bl, uint32_t bl_pitch, uint32_t rows, uint32_t tm) {
    uint32_t pb[48], n = 0;
    _inc(pb, &n, SUBCH_M2MF, 0x0220, 5);
    pb[n++] = tm; pb[n++] = bl_pitch; pb[n++] = rows; pb[n++] = 1U; pb[n++] = 0U;
    _inc(pb, &n, SUBCH_M2MF, 0x0238, 2); pb[n++] = (uint32_t)(dst_bl >> 32); pb[n++] = (uint32_t)dst_bl;
    _inc(pb, &n, SUBCH_M2MF, 0x030C, 2); pb[n++] = (uint32_t)(src_lin >> 32); pb[n++] = (uint32_t)src_lin;
    _inc(pb, &n, SUBCH_M2MF, 0x0314, 1); pb[n++] = src_pitch;
    _inc(pb, &n, SUBCH_M2MF, 0x034C, 2); pb[n++] = 0U; pb[n++] = 0U;
    _inc(pb, &n, SUBCH_M2MF, 0x031C, 2); pb[n++] = src_pitch; pb[n++] = rows;
    _inc(pb, &n, SUBCH_M2MF, 0x0300, 1); pb[n++] = 0x00100010U; /* EXEC_LINEAR_IN */
    return fermi_push_raw(ctx, pb, n, NULL);
}

static int _write_tic_tsc(fermi_ctx_t *ctx, uint32_t slot, const uint32_t tic[8], const uint32_t tsc[8]) {
    uint32_t pb[64], n = 0;
    _m2mf_inline(pb, &n, VA_TIC + (uint64_t)slot * 32U, tic, 8);
    _m2mf_inline(pb, &n, VA_TSC + (uint64_t)slot * 32U, tsc, 8);
    _inc(pb, &n, SUBCH_3D, 0x1334, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1330, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1338, 1); pb[n++] = 0;
    return fermi_push_raw(ctx, pb, n, NULL);
}

int fermi_tex_upload_dxt(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                         uint32_t dxt_fmt, const void *blocks, size_t block_bytes,
                         int linear_filter, fermi_adv_tex_t *out) {
    uint32_t bsz = (dxt_fmt == FERMI_TEX_DXT5) ? 16U : 8U;
    uint32_t nbx = (w + 3U) / 4U, nby = (h + 3U) / 4U, src_pitch = nbx * bsz;
    uint32_t tm = fermi_adv_tile_mode(nby), bl_pitch = _align(src_pitch, 64U);
    if (block_bytes < (size_t)src_pitch * nby) return -EINVAL;
    uint64_t tmp = fermi_alloc(ctx, (size_t)src_pitch * nby, 256, 0);
    if (!tmp) return -ENOMEM;
    fermi_write(ctx, tmp, blocks, (size_t)src_pitch * nby);
    uint64_t bl_va = fermi_bl_alloc((size_t)bl_pitch * _align(nby, _tile_y(tm)));
    int rc = _m2mf_swizzle(ctx, tmp, src_pitch, bl_va, bl_pitch, nby, tm);
    fermi_free(ctx, tmp);
    if (rc != 0) return rc;
    uint32_t slot = st->next_tic++;
    uint32_t tic[8] = {
        0x2C692480U | (dxt_fmt & 0x3FU), (uint32_t)bl_va,
        0xD0004000U | ((tm & 0xF0U) << 18) | (uint32_t)((bl_va >> 32) & 0xFFU),
        0x00300000U, 0x80000000U | w, (1U << 16) | h, 0x03000000U, 0
    };
    uint32_t tsc[8] = { 0, linear_filter ? 0x62U : 0x51U, 0, 0, 0, 0, 0, 0 };
    rc = _write_tic_tsc(ctx, slot, tic, tsc);
    if (rc == 0 && out) { *out = (fermi_adv_tex_t){ slot, w, h, 1, 0, tm, bl_va }; }
    return rc;
}

static void _box_downsample(const uint8_t *src, uint32_t sw, uint32_t sh, uint8_t *dst) {
    uint32_t dw = sw > 1U ? sw / 2U : 1U, dh = sh > 1U ? sh / 2U : 1U;
    for (uint32_t y = 0; y < dh; y++) {
        uint32_t y0 = y * 2U, y1 = (y0 + 1U < sh) ? y0 + 1U : y0;
        for (uint32_t x = 0; x < dw; x++) {
            uint32_t x0 = x * 2U, x1 = (x0 + 1U < sw) ? x0 + 1U : x0;
            const uint8_t *p00 = src + (y0*sw + x0)*4U, *p10 = src + (y0*sw + x1)*4U;
            const uint8_t *p01 = src + (y1*sw + x0)*4U, *p11 = src + (y1*sw + x1)*4U;
            uint8_t *o = dst + (y*dw + x)*4U;
            for (int c = 0; c < 4; c++) o[c] = (uint8_t)((p00[c] + p10[c] + p01[c] + p11[c] + 2U) >> 2);
        }
    }
}

int fermi_tex_upload_mips(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                          const void *rgba_l0, uint32_t max_levels, fermi_adv_tex_t *out) {
    uint32_t lvls = 1, cw = w, ch = h, total = 0, tm0 = fermi_adv_tile_mode(h);
    uint32_t l_off[12], l_tm[12], l_pitch[12], l_w[12], l_h[12];
    if (max_levels == 0 || max_levels > 10U) max_levels = 10U;
    for (uint32_t l = 0; l < max_levels; l++) {
        uint32_t tm = fermi_adv_tile_mode(ch), bl_p = _align(cw * 4U, 64U);
        l_off[l] = total; l_tm[l] = tm; l_pitch[l] = bl_p; l_w[l] = cw; l_h[l] = ch;
        total += bl_p * _align(ch, _tile_y(tm)); lvls = l + 1U;
        if (cw == 1U && ch == 1U) break;
        if (cw > 1U) cw >>= 1;
        if (ch > 1U) ch >>= 1;
    }
    uint64_t bl_va = fermi_bl_alloc(total);
    uint8_t *cur = (uint8_t *)malloc((size_t)w * h * 4U), *nxt = (uint8_t *)malloc((size_t)w * h * 4U);
    if (!cur || !nxt) { free(cur); free(nxt); return -ENOMEM; }
    memcpy(cur, rgba_l0, (size_t)w * h * 4U);
    int rc = 0;
    for (uint32_t l = 0; l < lvls && rc == 0; l++) {
        size_t sz = (size_t)l_w[l] * l_h[l] * 4U;
        uint64_t tmp = fermi_alloc(ctx, sz, 256, 0);
        if (!tmp) { rc = -ENOMEM; break; }
        fermi_write(ctx, tmp, cur, sz);
        rc = _m2mf_swizzle(ctx, tmp, l_w[l] * 4U, bl_va + l_off[l], l_pitch[l], l_h[l], l_tm[l]);
        fermi_free(ctx, tmp);
        if (l + 1U < lvls) { _box_downsample(cur, l_w[l], l_h[l], nxt); memcpy(cur, nxt, (size_t)l_w[l+1U]*l_h[l+1U]*4U); }
    }
    free(cur); free(nxt);
    if (rc != 0) return rc;
    uint32_t last = lvls - 1U, slot = st->next_tic++;
    uint32_t tic[8] = {
        0x2C692488U, (uint32_t)bl_va,
        0xD0004000U | ((tm0 & 0xF0U) << 18) | (uint32_t)((bl_va >> 32) & 0xFFU),
        0x00300000U, 0x80000000U | w, (last << 28) | (1U << 16) | h, 0x03000000U, last << 4
    };
    uint32_t tsc[8] = { 0, 0x000000E2U, 0x00F00000U, 0, 0, 0, 0, 0 }; /* LINEAR + MIP_LINEAR, MAX_LOD=15 */
    rc = _write_tic_tsc(ctx, slot, tic, tsc);
    if (rc == 0 && out) { *out = (fermi_adv_tex_t){ slot, w, h, lvls, 0, tm0, bl_va }; }
    return rc;
}

int fermi_tex_upload_cube(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t size,
                          const void *faces[6], fermi_adv_tex_t *out) {
    uint32_t tm = fermi_adv_tile_mode(size), bl_p = _align(size * 4U, 64U), tile_sz = 64U * _tile_y(tm);
    uint32_t face_sz = _align(bl_p * _align(size, _tile_y(tm)), tile_sz);
    uint64_t bl_va = fermi_bl_alloc((size_t)face_sz * 6U);
    size_t lin_sz = (size_t)size * size * 4U;
    uint64_t tmp = fermi_alloc(ctx, lin_sz, 256, 0);
    if (!tmp) return -ENOMEM;
    int rc = 0;
    for (int f = 0; f < 6 && rc == 0; f++) {
        fermi_write(ctx, tmp, faces[f], lin_sz);
        rc = _m2mf_swizzle(ctx, tmp, size * 4U, bl_va + (uint64_t)f * face_sz, bl_p, size, tm);
    }
    fermi_free(ctx, tmp);
    if (rc != 0) return rc;
    uint32_t slot = st->next_tic++;
    uint32_t tic[8] = {
        0x2C692488U, (uint32_t)bl_va,
        0xD000C000U | ((tm & 0xF0U) << 18) | (uint32_t)((bl_va >> 32) & 0xFFU),
        0x00300000U, 0x80000000U | size, (1U << 16) | size, 0x03000000U, 0
    };
    uint32_t tsc[8] = { 0x00000092U, 0x00000062U, 0, 0, 0, 0, 0, 0 };
    rc = _write_tic_tsc(ctx, slot, tic, tsc);
    if (rc == 0 && out) { *out = (fermi_adv_tex_t){ slot, size, size, 1, 1, tm, bl_va }; }
    return rc;
}

int fermi_tex_create_rt_view(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint64_t bl_va,
                             uint32_t w, uint32_t h, uint32_t tile_mode,
                             int is_r32f, int is_shadow_cmp, int linear_filter,
                             uint32_t *slot_out) {
    uint32_t tm = tile_mode ? tile_mode : fermi_adv_tile_mode(h), slot = st->next_tic++;
    uint32_t tic[8] = {
        is_r32f ? 0x3A4BFFCFU : 0x2C692488U, (uint32_t)bl_va,
        0xD0004000U | ((tm & 0xF0U) << 18) | (uint32_t)((bl_va >> 32) & 0xFFU),
        0x00300000U, 0x80000000U | w, (1U << 16) | h, 0x03000000U, 0
    };
    uint32_t tsc[8] = { 0x00000092U | (is_shadow_cmp ? 0x00000E00U : 0U), linear_filter ? 0x62U : 0x51U, 0,0,0,0,0,0 };
    int rc = _write_tic_tsc(ctx, slot, tic, tsc);
    if (rc == 0 && slot_out) *slot_out = slot;
    return rc;
}

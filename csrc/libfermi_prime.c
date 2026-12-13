/* libfermi_prime.c - v3.0 Ring-0 Lossless XRGB8888 PCIe DMA PRIME + v2.1 RGB565 Fallback */
#include "libfermi_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t g_lut565[65536];
static int      g_lut_ready = 0;

static void _init_lut(void) {
    if (g_lut_ready) return;
    for (uint32_t p = 0; p < 65536U; p++) {
        uint32_t r = ((p >> 11) & 31U) * 255U / 31U;
        uint32_t g = ((p >> 5) & 63U) * 255U / 63U;
        uint32_t b = (p & 31U) * 255U / 31U;
        g_lut565[p] = 0xFF000000U | (r << 16) | (g << 8) | b;
    }
    g_lut_ready = 1;
}

static void _copy_xrgb_rows(uint32_t *dst, const uint32_t *src, uint32_t rt_w, uint32_t w, uint32_t h) {
    if (rt_w == w) { memcpy(dst, src, (size_t)w * h * 4U); return; }
    for (uint32_t y = 0; y < h; y++)
        memcpy(dst + (size_t)y * w, src + (size_t)y * rt_w, (size_t)w * 4U);
}

static void _unpack_1x1(uint32_t *dst, const uint16_t *src, uint32_t rt_w, uint32_t w, uint32_t h) {
    if (rt_w == w) {
        size_t n = (size_t)w * h;
        for (size_t i = 0; i < n; i++) dst[i] = g_lut565[src[i]];
        return;
    }
    for (uint32_t y = 0; y < h; y++) {
        const uint16_t *sr = src + (size_t)y * rt_w;
        uint32_t *dr = dst + (size_t)y * w;
        for (uint32_t x = 0; x < w; x++) dr[x] = g_lut565[sr[x]];
    }
}

static void _unpack_2x2(uint32_t *dst, const uint16_t *src, uint32_t w, uint32_t h) {
    uint32_t hw = w / 2U, hh = h / 2U;
    for (uint32_t y = 0; y < hh; y++) {
        const uint16_t *sr = src + (size_t)y * hw;
        uint32_t *d0 = dst + (size_t)(y * 2U) * w, *d1 = d0 + w;
        for (uint32_t x = 0; x < hw; x++) {
            uint32_t px = g_lut565[sr[x]];
            d0[x * 2U] = px; d0[x * 2U + 1U] = px;
            d1[x * 2U] = px; d1[x * 2U + 1U] = px;
        }
    }
}

int fermi_prime_init(fermi_ctx_t *ctx, fermi_prime_t *pm, uint32_t rt_w, uint32_t w,
                     uint32_t h, int scale2x, const char *shader_dir) {
    if (!ctx || !pm) return -1;
    _init_lut();
    memset(pm, 0, sizeof(*pm));
    pm->gtt[0].dmabuf_fd = -1; pm->gtt[1].dmabuf_fd = -1;
    if (!shader_dir) shader_dir = FERMI_DEFAULT_DIST_DIR;
    pm->rt_w = rt_w; pm->w = w; pm->h = h; pm->scale2x = scale2x;

    char path[512];
    fermi_bridge_stat_t bs;
    if (fermi_bridge_stat(ctx, &bs) == 0 && bs.bridge_active && ((rt_w * h) & 1U) == 0) {
        size_t gsz = (size_t)rt_w * h * 4U;
        snprintf(path, sizeof(path), "%s/swizzle_xrgb8888_sm21.bin", shader_dir);
        if (fermi_load_kernel_file(ctx, path, &pm->code_xrgb) == 0 &&
            fermi_gtt_alloc(ctx, gsz, &pm->gtt[0]) == 0 &&
            fermi_gtt_alloc(ctx, gsz, &pm->gtt[1]) == 0) {
            pm->turbo_gtt = 1;
            pm->scale2x = 0; /* Full lossless 1:1 32-bit XRGB8888 over PCIe 2.0 DMA! */
            pm->ready = 1;
            return 0;
        }
        fermi_gtt_free(ctx, &pm->gtt[0]);
        fermi_gtt_free(ctx, &pm->gtt[1]);
    }

    size_t bsz = scale2x ? ((size_t)(rt_w / 2U) * (h / 2U) * 2U) : ((size_t)rt_w * h * 2U);
    snprintf(path, sizeof(path), "%s/pack_rgb565_1x1_sm21.bin", shader_dir);
    if (fermi_load_kernel_file(ctx, path, &pm->code_1x1) != 0) return -2;
    if (scale2x) {
        snprintf(path, sizeof(path), "%s/pack_rgb565_2x2_sm21.bin", shader_dir);
        if (fermi_load_kernel_file(ctx, path, &pm->code_2x2) != 0) return -3;
    }
    pm->pack_va[0] = fermi_alloc(ctx, bsz, 4096, 0);
    pm->pack_va[1] = fermi_alloc(ctx, bsz, 4096, 0);
    pm->tmp565 = (uint16_t *)malloc(bsz);
    if (!pm->pack_va[0] || !pm->pack_va[1] || !pm->tmp565) { fermi_prime_fini(ctx, pm); return -4; }
    pm->ready = 1;
    return 0;
}

void fermi_prime_fini(fermi_ctx_t *ctx, fermi_prime_t *pm) {
    if (!pm) return;
    if (pm->gtt[0].cpu_ptr || pm->gtt[0].gpu_va) fermi_gtt_free(ctx, &pm->gtt[0]);
    if (pm->gtt[1].cpu_ptr || pm->gtt[1].gpu_va) fermi_gtt_free(ctx, &pm->gtt[1]);
    if (ctx && pm->pack_va[0]) fermi_free(ctx, pm->pack_va[0]);
    if (ctx && pm->pack_va[1]) fermi_free(ctx, pm->pack_va[1]);
    free(pm->tmp565);
    memset(pm, 0, sizeof(*pm));
    pm->gtt[0].dmabuf_fd = -1; pm->gtt[1].dmabuf_fd = -1;
}

static int _launch_pack(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t src_va, uint64_t dst_va, int async) {
    uint8_t cb[32] = { 0 };
    memcpy(cb + 0, &src_va, 8);
    memcpy(cb + 8, &dst_va, 8);
    if (pm->turbo_gtt) {
        uint32_t n_pairs = (pm->rt_w * pm->h) / 2U;
        uint32_t gx = (n_pairs + 255U) / 256U;
        memcpy(cb + 16, &n_pairs, 4);
        return fermi_launch(ctx, pm->code_xrgb, gx, 1, 1, 256, 1, 1, 24, 0, cb, 24, async, NULL);
    }
    if (pm->scale2x) {
        uint32_t sw = pm->rt_w, dw2 = pm->rt_w / 4U;
        memcpy(cb + 16, &sw, 4); memcpy(cb + 20, &dw2, 4);
        return fermi_launch(ctx, pm->code_2x2, dw2 / 32U, (pm->h / 2U) / 8U, 1, 32, 8, 1, 24, 0, cb, 24, async, NULL);
    }
    uint32_t n_pairs = (pm->rt_w * pm->h) / 2U;
    uint32_t gx = (n_pairs + 255U) / 256U;
    memcpy(cb + 16, &n_pairs, 4);
    return fermi_launch(ctx, pm->code_1x1, gx, 1, 1, 256, 1, 1, 24, 0, cb, 24, async, NULL);
}

int fermi_prime_present_xrgb(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t src_fb_va,
                             uint32_t *dst_xrgb) {
    if (!ctx || !pm || !pm->ready || !dst_xrgb) return -1;
    if (pm->turbo_gtt) {
        if (!pm->pending) {
            if (_launch_pack(ctx, pm, src_fb_va, pm->gtt[pm->cur].gpu_va, 0) != 0) return -2;
            _copy_xrgb_rows(dst_xrgb, (const uint32_t *)pm->gtt[pm->cur].cpu_ptr, pm->rt_w, pm->w, pm->h);
            pm->cur ^= 1; pm->pending = 1;
        } else {
            int cur = pm->cur, prev = cur ^ 1;
            if (_launch_pack(ctx, pm, src_fb_va, pm->gtt[cur].gpu_va, 1) != 0) return -2;
            _copy_xrgb_rows(dst_xrgb, (const uint32_t *)pm->gtt[prev].cpu_ptr, pm->rt_w, pm->w, pm->h);
            fermi_sync(ctx, NULL, NULL);
            pm->cur ^= 1;
        }
        return 0;
    }
    size_t bsz = pm->scale2x ? ((size_t)(pm->rt_w / 2U) * (pm->h / 2U) * 2U) : ((size_t)pm->rt_w * pm->h * 2U);
    if (!pm->pending) {
        if (_launch_pack(ctx, pm, src_fb_va, pm->pack_va[pm->cur], 0) != 0) return -2;
        if (fermi_read(ctx, pm->pack_va[pm->cur], pm->tmp565, bsz) != 0) return -3;
        pm->cur ^= 1; pm->pending = 1;
    } else {
        uint64_t cur_va = pm->pack_va[pm->cur], prev_va = pm->pack_va[pm->cur ^ 1];
        if (_launch_pack(ctx, pm, src_fb_va, cur_va, 1) != 0) return -2;
        if (fermi_read(ctx, prev_va, pm->tmp565, bsz) != 0) return -3;
        fermi_sync(ctx, NULL, NULL);
        pm->cur ^= 1;
    }
    if (pm->scale2x) _unpack_2x2(dst_xrgb, pm->tmp565, pm->w, pm->h);
    else _unpack_1x1(dst_xrgb, pm->tmp565, pm->rt_w, pm->w, pm->h);
    return 0;
}

int fermi_prime_submit_async(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t src_fb_va) {
    if (!ctx || !pm || !pm->ready) return -1;
    uint64_t dst = pm->turbo_gtt ? pm->gtt[pm->cur].gpu_va : pm->pack_va[pm->cur];
    if (_launch_pack(ctx, pm, src_fb_va, dst, 1) != 0) return -2;
    pm->cur ^= 1; pm->pending = 1;
    return 0;
}

int fermi_prime_read_prev_xrgb(fermi_ctx_t *ctx, fermi_prime_t *pm, uint32_t *dst_xrgb) {
    if (!ctx || !pm || !pm->ready || !pm->pending || !dst_xrgb) return 0;
    if (fermi_sync(ctx, NULL, NULL) != 0) return -1;
    if (pm->turbo_gtt) {
        _copy_xrgb_rows(dst_xrgb, (const uint32_t *)pm->gtt[pm->cur ^ 1].cpu_ptr, pm->rt_w, pm->w, pm->h);
        return 0;
    }
    size_t bsz = pm->scale2x ? ((size_t)(pm->rt_w / 2U) * (pm->h / 2U) * 2U) : ((size_t)pm->rt_w * pm->h * 2U);
    if (fermi_read(ctx, pm->pack_va[pm->cur ^ 1], pm->tmp565, bsz) != 0) return -2;
    if (pm->scale2x) _unpack_2x2(dst_xrgb, pm->tmp565, pm->w, pm->h);
    else _unpack_1x1(dst_xrgb, pm->tmp565, pm->rt_w, pm->w, pm->h);
    return 0;
}

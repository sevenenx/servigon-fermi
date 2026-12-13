/* libfermi_3d_ext.c - Custom JIT Shader 0x9197 Draw Engine (Vulkan, GLES2, Desktop GL) */
#include "libfermi_internal.h"

#include <string.h>

#define SUBCH_3D      1U
#define SUBCH_M2MF    2U
#define TILE_16GOB    0x40U
#define VA_CB0_VP     0x20140200ULL
#define VA_CB0_FP     0x20140300ULL

static inline uint32_t _f2u(float v) { uint32_t u; memcpy(&u, &v, 4); return u; }
static inline void _inc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (1U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}
static inline void _noninc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (3U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}

int fermi_3d_render_custom(fermi_ctx_t *ctx, const fermi_3d_state_t *st,
                           const fermi_3d_draw_t *draws, uint32_t count,
                           const float clear4[4], int clear_mask, int detile,
                           uint64_t *gpu_ns) {
    uint32_t pb[3600], n = 0;
    _inc(pb, &n, SUBCH_3D, 0x0FF4, 2); pb[n++] = st->width << 16; pb[n++] = st->height << 16;
    _inc(pb, &n, SUBCH_3D, 0x0800, 9);
    pb[n++] = (uint32_t)(st->rt_bl_va >> 32); pb[n++] = (uint32_t)st->rt_bl_va;
    pb[n++] = st->width; pb[n++] = st->height;
    pb[n++] = 0xD5U; pb[n++] = TILE_16GOB; pb[n++] = 1; pb[n++] = 0; pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x0FE0, 5);
    pb[n++] = (uint32_t)(st->zeta_va >> 32); pb[n++] = (uint32_t)st->zeta_va;
    pb[n++] = 0x0AU; pb[n++] = TILE_16GOB; pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1538, 1); pb[n++] = 1;
    _inc(pb, &n, SUBCH_3D, 0x1228, 3); pb[n++] = st->width; pb[n++] = st->height; pb[n++] = 0x10001U;
    _inc(pb, &n, SUBCH_3D, 0x179C, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x0A00, 6);
    pb[n++] = _f2u((float)st->width * 0.5f);  pb[n++] = _f2u(-(float)st->height * 0.5f); pb[n++] = _f2u(0.5f);
    pb[n++] = _f2u((float)st->width * 0.5f);  pb[n++] = _f2u((float)st->height * 0.5f);  pb[n++] = _f2u(0.5f);
    _inc(pb, &n, SUBCH_3D, 0x0C00, 2); pb[n++] = st->width << 16; pb[n++] = st->height << 16;
    _inc(pb, &n, SUBCH_3D, 0x0E00, 3); pb[n++] = 1; pb[n++] = st->width << 16; pb[n++] = st->height << 16;
    if (clear_mask) {
        _inc(pb, &n, SUBCH_3D, 0x0D80, 4);
        for (int i = 0; i < 4; i++) pb[n++] = _f2u(clear4[i]);
        _inc(pb, &n, SUBCH_3D, 0x0D90, 1); pb[n++] = _f2u(1.0f);
        _inc(pb, &n, SUBCH_3D, 0x19D0, 1); pb[n++] = (uint32_t)clear_mask;
    }
    _inc(pb, &n, SUBCH_3D, 0x1608, 2); pb[n++] = 0; pb[n++] = 0x20100000U;
    _inc(pb, &n, SUBCH_3D, 0x021C, 1); pb[n++] = 0x1111U;
    _inc(pb, &n, SUBCH_3D, 0x1160, 4);
    pb[n++] = 0x38200000U; pb[n++] = 0x38200000U | (16U << 7);
    pb[n++] = 0x38200000U | (32U << 7); pb[n++] = 0x38200000U | (48U << 7);
    _inc(pb, &n, SUBCH_3D, 0x130C, 1); pb[n++] = 0x201U;

    for (uint32_t i = 0; i < count; i++) {
        const fermi_3d_draw_t *d = &draws[i];
        if (n + 200U >= 3580U) break;
        _inc(pb, &n, SUBCH_3D, 0x0110, 1); pb[n++] = 0;
        _inc(pb, &n, SUBCH_3D, 0x2040, 2); pb[n++] = 0x11U; pb[n++] = d->vp_off;
        _inc(pb, &n, SUBCH_3D, 0x204C, 1); pb[n++] = d->vp_gpr ? d->vp_gpr : 32U;
        _inc(pb, &n, SUBCH_3D, 0x2140, 2); pb[n++] = 0x51U; pb[n++] = d->fp_off;
        _inc(pb, &n, SUBCH_3D, 0x214C, 1); pb[n++] = d->fp_gpr ? d->fp_gpr : 32U;
        if (d->vp_cb0 && d->vp_cb0_words > 0) {
            uint32_t nw = d->vp_cb0_words > 64U ? 64U : d->vp_cb0_words;
            _inc(pb, &n, SUBCH_3D, 0x2380, 4);
            pb[n++] = 256; pb[n++] = (uint32_t)(VA_CB0_VP >> 32); pb[n++] = (uint32_t)VA_CB0_VP; pb[n++] = 0;
            _noninc(pb, &n, SUBCH_3D, 0x2390, nw);
            for (uint32_t k = 0; k < nw; k++) pb[n++] = d->vp_cb0[k];
            _inc(pb, &n, SUBCH_3D, 0x2410, 1); pb[n++] = 1;
        }
        if (d->fp_cb0 && d->fp_cb0_words > 0) {
            uint32_t nw = d->fp_cb0_words > 64U ? 64U : d->fp_cb0_words;
            _inc(pb, &n, SUBCH_3D, 0x2380, 4);
            pb[n++] = 256; pb[n++] = (uint32_t)(VA_CB0_FP >> 32); pb[n++] = (uint32_t)VA_CB0_FP; pb[n++] = 0;
            _noninc(pb, &n, SUBCH_3D, 0x2390, nw);
            for (uint32_t k = 0; k < nw; k++) pb[n++] = d->fp_cb0[k];
            _inc(pb, &n, SUBCH_3D, 0x2490, 1); pb[n++] = 1;
        }
        _inc(pb, &n, SUBCH_3D, 0x2484, 1); pb[n++] = (d->tex_slot << 9) | 1U;
        _inc(pb, &n, SUBCH_3D, 0x2480, 1); pb[n++] = (d->tex_slot << 12) | 1U;
        _inc(pb, &n, SUBCH_3D, 0x12CC, 1); pb[n++] = (d->flags & 4U) ? 1U : 0U;
        _inc(pb, &n, SUBCH_3D, 0x12E8, 1); pb[n++] = (d->flags & 8U) ? 1U : 0U;
        _inc(pb, &n, SUBCH_3D, 0x1918, 3);
        pb[n++] = (d->flags & 1U) ? 1U : 0U; pb[n++] = 0x0901U; pb[n++] = 0x0405U;
        if (d->flags & 2U) {
            _inc(pb, &n, SUBCH_3D, 0x1340, 5);
            pb[n++] = 0x8006U; pb[n++] = 0x4302U; pb[n++] = 0x4303U; pb[n++] = 0x8006U; pb[n++] = 0x4001U;
            _inc(pb, &n, SUBCH_3D, 0x1358, 3); pb[n++] = 0x4303U; pb[n++] = 1; pb[n++] = 1;
        } else {
            _inc(pb, &n, SUBCH_3D, 0x135C, 2); pb[n++] = 0; pb[n++] = 0;
        }
        uint32_t stride = d->v_stride ? d->v_stride : 64U;
        uint64_t ve = d->mesh.v_va + d->mesh.v_bytes - 1U;
        _inc(pb, &n, SUBCH_3D, 0x1C00, 3);
        pb[n++] = 0x1000U | (stride & 0xFFFU); pb[n++] = (uint32_t)(d->mesh.v_va >> 32); pb[n++] = (uint32_t)d->mesh.v_va;
        _inc(pb, &n, SUBCH_3D, 0x1F00, 2); pb[n++] = (uint32_t)(ve >> 32); pb[n++] = (uint32_t)ve;
        if (d->mesh.i_va && d->mesh.i_count > 0) {
            uint64_t ie = d->mesh.i_va + d->mesh.i_bytes - 1U;
            _inc(pb, &n, SUBCH_3D, 0x17C8, 5);
            pb[n++] = (uint32_t)(d->mesh.i_va >> 32); pb[n++] = (uint32_t)d->mesh.i_va;
            pb[n++] = (uint32_t)(ie >> 32); pb[n++] = (uint32_t)ie; pb[n++] = 2U;
            _inc(pb, &n, SUBCH_3D, 0x1618, 1); pb[n++] = 4U;
            _inc(pb, &n, SUBCH_3D, 0x17DC, 2); pb[n++] = 0; pb[n++] = d->mesh.i_count;
            _inc(pb, &n, SUBCH_3D, 0x1614, 1); pb[n++] = 0;
        } else {
            _inc(pb, &n, SUBCH_3D, 0x1618, 1); pb[n++] = 4U;
            _inc(pb, &n, SUBCH_3D, 0x0D74, 2); pb[n++] = d->first_vtx; pb[n++] = d->vtx_count;
            _inc(pb, &n, SUBCH_3D, 0x1614, 1); pb[n++] = 0;
        }
    }
    _inc(pb, &n, SUBCH_3D, 0x1538, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x12CC, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x135C, 2); pb[n++] = 0; pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1918, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1114, 1); pb[n++] = 0;
    if (detile) {
        _inc(pb, &n, SUBCH_3D, 0x0110, 1); pb[n++] = 0;
        _inc(pb, &n, SUBCH_M2MF, 0x0204, 5);
        pb[n++] = TILE_16GOB; pb[n++] = st->pitch; pb[n++] = st->height; pb[n++] = 1; pb[n++] = 0;
        _inc(pb, &n, SUBCH_M2MF, 0x0318, 1); pb[n++] = st->pitch;
        _inc(pb, &n, SUBCH_M2MF, 0x030C, 2);
        pb[n++] = (uint32_t)(st->rt_bl_va >> 32); pb[n++] = (uint32_t)st->rt_bl_va;
        _inc(pb, &n, SUBCH_M2MF, 0x0238, 2);
        pb[n++] = (uint32_t)(st->fb_va >> 32); pb[n++] = (uint32_t)st->fb_va;
        _inc(pb, &n, SUBCH_M2MF, 0x0344, 2); pb[n++] = 0; pb[n++] = 0;
        _inc(pb, &n, SUBCH_M2MF, 0x031C, 2); pb[n++] = st->pitch; pb[n++] = st->height;
        _inc(pb, &n, SUBCH_M2MF, 0x0300, 1); pb[n++] = 0x00100100U;
    }
    return fermi_push_raw(ctx, pb, n, gpu_ns);
}

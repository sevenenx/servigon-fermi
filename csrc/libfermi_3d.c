/* libfermi_3d.c - Native C 0x9197 Block-Linear Z32+TEX+Blinn-Phong Engine */
#include "libfermi_internal.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define SUBCH_3D      1U
#define SUBCH_M2MF    2U
#define TILE_16GOB    0x40U
#define VA_CB0_VP     0x20140200ULL
#define VA_CB0_FP     0x20140300ULL
#define VA_TIC        0x20180000ULL
#define VA_TSC        0x20190000ULL

static inline uint32_t _f2u(float v) {
    uint32_t u;
    memcpy(&u, &v, 4);
    return u;
}

static inline void _inc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (1U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}

static inline void _noninc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (3U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}

static void _m2mf_inline(uint32_t *pb, uint32_t *n, uint64_t va, const uint32_t *w, uint32_t cnt) {
    _inc(pb, n, SUBCH_M2MF, 0x0238, 2);
    pb[(*n)++] = (uint32_t)(va >> 32);
    pb[(*n)++] = (uint32_t)va;
    _inc(pb, n, SUBCH_M2MF, 0x031C, 2);
    pb[(*n)++] = cnt * 4U;
    pb[(*n)++] = 1U;
    _inc(pb, n, SUBCH_M2MF, 0x0300, 1);
    pb[(*n)++] = 0x00100111U;
    _noninc(pb, n, SUBCH_M2MF, 0x0304, cnt);
    for (uint32_t i = 0; i < cnt; i++) pb[(*n)++] = w[i];
}

int fermi_3d_init(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                  const char *shader_dir) {
    memset(st, 0, sizeof(*st));
    st->width = w;
    st->height = h;
    st->pitch = w * 4U;
    st->fb_va = fermi_alloc(ctx, (size_t)st->pitch * h, 4096, 0);
    if (!st->fb_va) return -ENOMEM;
    st->rt_bl_va = FERMI_VA_TILED_RT;
    st->zeta_va = FERMI_VA_TILED_Z;
    char p[512];
    snprintf(p, sizeof(p), "%s/vp_pbr3d_sm21.bin", shader_dir);
    int rc = fermi_load_kernel_file(ctx, p, &st->vp_off);
    if (rc != 0) return rc;
    snprintf(p, sizeof(p), "%s/fp_phong_tex_sm21.bin", shader_dir);
    return fermi_load_kernel_file(ctx, p, &st->fp_off);
}

int fermi_3d_upload_tex(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                        const void *rgba, int linear_filter, uint32_t *slot_out) {
    uint32_t pitch = w * 4U;
    uint64_t tva = fermi_alloc(ctx, (size_t)pitch * h, 256, 0);
    if (!tva) return -ENOMEM;
    int rc = fermi_write(ctx, tva, rgba, (size_t)pitch * h);
    if (rc != 0) return rc;
    uint32_t slot = st->next_tic++;
    uint32_t tic[8] = {
        0x2C692488U, (uint32_t)tva, 0xD005D000U | (uint32_t)((tva >> 32) & 0xFFU),
        pitch, w, (1U << 16) | h, 0, 0
    };
    uint32_t tsc[8] = { 0, linear_filter ? 0x62U : 0x51U, 0, 0, 0, 0, 0, 0 };
    uint32_t pb[64], n = 0;
    _m2mf_inline(pb, &n, VA_TIC + (uint64_t)slot * 32U, tic, 8);
    _m2mf_inline(pb, &n, VA_TSC + (uint64_t)slot * 32U, tsc, 8);
    _inc(pb, &n, SUBCH_3D, 0x1334, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1330, 1); pb[n++] = 0;
    _inc(pb, &n, SUBCH_3D, 0x1338, 1); pb[n++] = 0;
    rc = fermi_push_raw(ctx, pb, n, NULL);
    if (rc == 0 && slot_out) *slot_out = slot;
    return rc;
}

static void _emit_begin(uint32_t *pb, uint32_t *n, const fermi_3d_state_t *st, const float c4[4]) {
    _inc(pb, n, SUBCH_3D, 0x0FF4, 2); pb[(*n)++] = st->width << 16; pb[(*n)++] = st->height << 16;
    _inc(pb, n, SUBCH_3D, 0x0800, 9);
    pb[(*n)++] = (uint32_t)(st->rt_bl_va >> 32); pb[(*n)++] = (uint32_t)st->rt_bl_va;
    pb[(*n)++] = st->width; pb[(*n)++] = st->height;
    pb[(*n)++] = 0xD5U; pb[(*n)++] = TILE_16GOB; pb[(*n)++] = 1; pb[(*n)++] = 0; pb[(*n)++] = 0;
    _inc(pb, n, SUBCH_3D, 0x0FE0, 5);
    pb[(*n)++] = (uint32_t)(st->zeta_va >> 32); pb[(*n)++] = (uint32_t)st->zeta_va;
    pb[(*n)++] = 0x0AU; pb[(*n)++] = TILE_16GOB; pb[(*n)++] = 0;
    _inc(pb, n, SUBCH_3D, 0x1538, 1); pb[(*n)++] = 1;
    _inc(pb, n, SUBCH_3D, 0x1228, 3); pb[(*n)++] = st->width; pb[(*n)++] = st->height; pb[(*n)++] = 0x10001U;
    _inc(pb, n, SUBCH_3D, 0x179C, 1); pb[(*n)++] = 0;
    _inc(pb, n, SUBCH_3D, 0x0A00, 6);
    pb[(*n)++] = _f2u((float)st->width * 0.5f);  pb[(*n)++] = _f2u(-(float)st->height * 0.5f); pb[(*n)++] = _f2u(0.5f);
    pb[(*n)++] = _f2u((float)st->width * 0.5f);  pb[(*n)++] = _f2u((float)st->height * 0.5f);  pb[(*n)++] = _f2u(0.5f);
    _inc(pb, n, SUBCH_3D, 0x0C00, 2); pb[(*n)++] = st->width << 16; pb[(*n)++] = st->height << 16;
    _inc(pb, n, SUBCH_3D, 0x0E00, 3); pb[(*n)++] = 1; pb[(*n)++] = st->width << 16; pb[(*n)++] = st->height << 16;
    _inc(pb, n, SUBCH_3D, 0x0D80, 4);
    for (int i = 0; i < 4; i++) pb[(*n)++] = _f2u(c4[i]);
    _inc(pb, n, SUBCH_3D, 0x0D90, 1); pb[(*n)++] = _f2u(1.0f);
    _inc(pb, n, SUBCH_3D, 0x19D0, 1); pb[(*n)++] = 0x3DU;
    _inc(pb, n, SUBCH_3D, 0x1608, 2); pb[(*n)++] = 0; pb[(*n)++] = 0x20100000U;
    _inc(pb, n, SUBCH_3D, 0x021C, 1); pb[(*n)++] = 0x1111U;
    _inc(pb, n, SUBCH_3D, 0x2040, 2); pb[(*n)++] = 0x11U; pb[(*n)++] = st->vp_off;
    _inc(pb, n, SUBCH_3D, 0x204C, 1); pb[(*n)++] = 32;
    _inc(pb, n, SUBCH_3D, 0x2140, 2); pb[(*n)++] = 0x51U; pb[(*n)++] = st->fp_off;
    _inc(pb, n, SUBCH_3D, 0x214C, 1); pb[(*n)++] = 20;
    _inc(pb, n, SUBCH_3D, 0x1160, 4);
    pb[(*n)++] = 0x38200000U; pb[(*n)++] = 0x38200000U | (16U << 7);
    pb[(*n)++] = 0x38200000U | (32U << 7); pb[(*n)++] = 0x38200000U | (48U << 7);
    _inc(pb, n, SUBCH_3D, 0x130C, 1); pb[(*n)++] = 0x201U;
}

static void _emit_obj(uint32_t *pb, uint32_t *n, const fermi_3d_obj_t *o,
                      const float l3[3], const float c3[3]) {
    uint64_t ve = o->mesh.v_va + o->mesh.v_bytes - 1U;
    uint64_t ie = o->mesh.i_va + o->mesh.i_bytes - 1U;
    _inc(pb, n, SUBCH_3D, 0x0110, 1); pb[(*n)++] = 0;
    _inc(pb, n, SUBCH_3D, 0x2380, 4);
    pb[(*n)++] = 256; pb[(*n)++] = (uint32_t)(VA_CB0_VP >> 32); pb[(*n)++] = (uint32_t)VA_CB0_VP; pb[(*n)++] = 0;
    _noninc(pb, n, SUBCH_3D, 0x2390, 32);
    for (int i = 0; i < 16; i++) pb[(*n)++] = _f2u(o->mvp[i]);
    for (int i = 0; i < 16; i++) pb[(*n)++] = _f2u(o->model[i]);
    _inc(pb, n, SUBCH_3D, 0x2410, 1); pb[(*n)++] = 1;
    _inc(pb, n, SUBCH_3D, 0x2380, 4);
    pb[(*n)++] = 256; pb[(*n)++] = (uint32_t)(VA_CB0_FP >> 32); pb[(*n)++] = (uint32_t)VA_CB0_FP; pb[(*n)++] = 0;
    _noninc(pb, n, SUBCH_3D, 0x2390, 12);
    pb[(*n)++] = _f2u(l3[0]); pb[(*n)++] = _f2u(l3[1]); pb[(*n)++] = _f2u(l3[2]); pb[(*n)++] = _f2u(o->ambient);
    pb[(*n)++] = _f2u(c3[0]); pb[(*n)++] = _f2u(c3[1]); pb[(*n)++] = _f2u(c3[2]); pb[(*n)++] = _f2u(o->diffuse);
    pb[(*n)++] = _f2u(o->specular); pb[(*n)++] = _f2u(o->tex_weight); pb[(*n)++] = _f2u(o->alpha); pb[(*n)++] = 0;
    _inc(pb, n, SUBCH_3D, 0x2490, 1); pb[(*n)++] = 1;
    _inc(pb, n, SUBCH_3D, 0x2484, 1); pb[(*n)++] = (o->tex_slot << 9) | 1U;
    _inc(pb, n, SUBCH_3D, 0x2480, 1); pb[(*n)++] = (o->tex_slot << 12) | 1U;
    _inc(pb, n, SUBCH_3D, 0x12CC, 1); pb[(*n)++] = (o->flags & 4U) ? 1U : 0U;
    _inc(pb, n, SUBCH_3D, 0x12E8, 1); pb[(*n)++] = (o->flags & 8U) ? 1U : 0U;
    _inc(pb, n, SUBCH_3D, 0x1918, 1); pb[(*n)++] = (o->flags & 1U) ? 1U : 0U;
    if (o->flags & 2U) {
        _inc(pb, n, SUBCH_3D, 0x1340, 5);
        pb[(*n)++] = 0x8006U; pb[(*n)++] = 0x4302U; pb[(*n)++] = 0x4303U; pb[(*n)++] = 0x8006U; pb[(*n)++] = 0x4001U;
        _inc(pb, n, SUBCH_3D, 0x1358, 3); pb[(*n)++] = 0x4303U; pb[(*n)++] = 1; pb[(*n)++] = 1;
    } else {
        _inc(pb, n, SUBCH_3D, 0x135C, 2); pb[(*n)++] = 0; pb[(*n)++] = 0;
    }
    _inc(pb, n, SUBCH_3D, 0x1C00, 3);
    pb[(*n)++] = 0x1040U; pb[(*n)++] = (uint32_t)(o->mesh.v_va >> 32); pb[(*n)++] = (uint32_t)o->mesh.v_va;
    _inc(pb, n, SUBCH_3D, 0x1F00, 2); pb[(*n)++] = (uint32_t)(ve >> 32); pb[(*n)++] = (uint32_t)ve;
    _inc(pb, n, SUBCH_3D, 0x17C8, 5);
    pb[(*n)++] = (uint32_t)(o->mesh.i_va >> 32); pb[(*n)++] = (uint32_t)o->mesh.i_va;
    pb[(*n)++] = (uint32_t)(ie >> 32); pb[(*n)++] = (uint32_t)ie; pb[(*n)++] = 2U;
    _inc(pb, n, SUBCH_3D, 0x1618, 1); pb[(*n)++] = 4U;
    _inc(pb, n, SUBCH_3D, 0x17DC, 2); pb[(*n)++] = 0; pb[(*n)++] = o->mesh.i_count;
    _inc(pb, n, SUBCH_3D, 0x1614, 1); pb[(*n)++] = 0;
}

int fermi_3d_render(fermi_ctx_t *ctx, const fermi_3d_state_t *st,
                    const fermi_3d_obj_t *objs, uint32_t count,
                    const float light3[3], const float cam3[3],
                    const float clear4[4], int detile, uint64_t *gpu_ns) {
    uint32_t pb[3600], n = 0;
    _emit_begin(pb, &n, st, clear4);
    for (uint32_t i = 0; i < count; i++) _emit_obj(pb, &n, &objs[i], light3, cam3);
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

int fermi_3d_read_rgba(fermi_ctx_t *ctx, const fermi_3d_state_t *st, void *dst_rgba) {
    return fermi_read(ctx, st->fb_va, dst_rgba, (size_t)st->pitch * st->height);
}

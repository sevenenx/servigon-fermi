/* libfermi_3d_adv.c - GF108M 0x9197 MRT (4x RT), MSAA 4x + HW Resolve, Z24S8 Stencil & UBOs */
#include "fermi_adv.h"
#include "fermi_sc.h"

#include <string.h>

#define SUBCH_3D      1U
#define SUBCH_M2MF    2U
#define VA_CB0_VP     0x20140200ULL
#define VA_CB0_FP     0x20140300ULL

static inline uint32_t _f2u(float v) { uint32_t u; memcpy(&u, &v, 4); return u; }
static inline void _inc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (1U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}
static inline void _noninc(uint32_t *pb, uint32_t *n, uint32_t sc, uint32_t m, uint32_t cnt) {
    pb[(*n)++] = (3U << 29) | ((cnt & 0x1FFFU) << 16) | ((sc & 7U) << 13) | ((m >> 2) & 0xFFFU);
}
static inline void _m1(uint32_t *pb, uint32_t *n, uint32_t m, uint32_t v) { _inc(pb, n, SUBCH_3D, m, 1); pb[(*n)++] = v; }

static void _emit_pass_setup(uint32_t *pb, uint32_t *n, const fermi_adv_pass_t *p) {
    uint32_t nrt = (p->n_rt >= 1U && p->n_rt <= 4U) ? p->n_rt : 1U;
    uint32_t sw = p->msaa4 ? p->w * 2U : p->w, sh = p->msaa4 ? p->h * 2U : p->h;
    uint32_t tm = p->tile_mode ? p->tile_mode : fermi_adv_tile_mode(sh), rt_ctl = nrt;
    _inc(pb, n, SUBCH_3D, 0x0FF4, 2); pb[(*n)++] = p->w << 16; pb[(*n)++] = p->h << 16;
    for (uint32_t i = 0; i < nrt; i++) {
        uint64_t va = p->rt_va[i] ? p->rt_va[i] : (FERMI_VA_TILED_RT + (uint64_t)i * 0x00400000ULL);
        rt_ctl |= (i << (4U + i * 3U));
        _inc(pb, n, SUBCH_3D, 0x0800U + i * 0x40U, 9);
        pb[(*n)++] = (uint32_t)(va >> 32); pb[(*n)++] = (uint32_t)va; pb[(*n)++] = sw; pb[(*n)++] = sh;
        pb[(*n)++] = p->rt_fmt[i] ? p->rt_fmt[i] : FERMI_RT_FMT_RGBA8; pb[(*n)++] = tm; pb[(*n)++] = 1U; pb[(*n)++] = 0; pb[(*n)++] = 0;
    }
    _m1(pb, n, 0x0F90, 1U); _m1(pb, n, 0x0FAC, nrt > 1U ? 1U : 0U);
    _inc(pb, n, SUBCH_3D, 0x1A00, 4); pb[(*n)++] = 0x1111U; pb[(*n)++] = 0x1111U; pb[(*n)++] = 0x1111U; pb[(*n)++] = 0x1111U;
    _m1(pb, n, 0x121C, rt_ctl);
    _m1(pb, n, 0x1534, p->msaa4 ? 1U : 0U); _m1(pb, n, 0x15D0, p->msaa4 ? 2U : 0U);
    uint64_t zva = p->use_z24s8 ? FERMI_VA_TILED_Z24S8 : FERMI_VA_TILED_Z;
    _inc(pb, n, SUBCH_3D, 0x0FE0, 5);
    pb[(*n)++] = (uint32_t)(zva >> 32); pb[(*n)++] = (uint32_t)zva; pb[(*n)++] = p->use_z24s8 ? 0x16U : 0x0AU; pb[(*n)++] = tm; pb[(*n)++] = 0;
    _m1(pb, n, 0x1538, 1U);
    _inc(pb, n, SUBCH_3D, 0x1228, 3); pb[(*n)++] = sw; pb[(*n)++] = sh; pb[(*n)++] = 0x10001U;
    _m1(pb, n, 0x179C, 0U);
    _inc(pb, n, SUBCH_3D, 0x0A00, 6);
    pb[(*n)++] = _f2u((float)p->w*0.5f); pb[(*n)++] = _f2u(-(float)p->h*0.5f); pb[(*n)++] = _f2u(0.5f);
    pb[(*n)++] = _f2u((float)p->w*0.5f); pb[(*n)++] = _f2u((float)p->h*0.5f);  pb[(*n)++] = _f2u(0.5f);
    _inc(pb, n, SUBCH_3D, 0x0C00, 2); pb[(*n)++] = p->w << 16; pb[(*n)++] = p->h << 16;
    _inc(pb, n, SUBCH_3D, 0x0E00, 3); pb[(*n)++] = 1U; pb[(*n)++] = p->w << 16; pb[(*n)++] = p->h << 16;
    if (p->clear_mask) {
        _inc(pb, n, SUBCH_3D, 0x0D80, 4); for (int i = 0; i < 4; i++) pb[(*n)++] = _f2u(p->clear_rgba[i]);
        _m1(pb, n, 0x0D90, _f2u(1.0f)); _m1(pb, n, 0x0DA0, p->clear_stencil & 0xFFU);
        for (uint32_t rt = 0; rt < nrt; rt++) {
            uint32_t m = (rt == 0) ? p->clear_mask : (p->clear_mask & 0x3CU);
            if (m) _m1(pb, n, 0x19D0, m | (rt << 6));
        }
    }
    _m1(pb, n, 0x1380, p->stencil_en ? 1U : 0U);
    if (p->stencil_en) {
        _inc(pb, n, SUBCH_3D, 0x1384, 7);
        pb[(*n)++] = p->stencil_fail ? p->stencil_fail : 0x1E00U;
        pb[(*n)++] = p->stencil_zfail ? p->stencil_zfail : 0x1E00U;
        pb[(*n)++] = p->stencil_zpass ? p->stencil_zpass : 0x1E00U;
        pb[(*n)++] = p->stencil_func ? p->stencil_func : 0x207U;
        pb[(*n)++] = p->stencil_ref & 0xFFU; pb[(*n)++] = p->stencil_mask ? p->stencil_mask : 0xFFU; pb[(*n)++] = p->stencil_wmask & 0xFFU;
    }
    _inc(pb, n, SUBCH_3D, 0x1608, 2); pb[(*n)++] = 0; pb[(*n)++] = 0x20100000U;
    _m1(pb, n, 0x021C, 0x1111U);
}

static void _emit_cb(uint32_t *pb, uint32_t *n, uint64_t va, const uint32_t *w, uint32_t nw, uint32_t bind_m) {
    if (!w || nw == 0) return;
    if (nw > 64U) nw = 64U;
    _inc(pb, n, SUBCH_3D, 0x2380, 4); pb[(*n)++] = 256; pb[(*n)++] = (uint32_t)(va >> 32); pb[(*n)++] = (uint32_t)va; pb[(*n)++] = 0;
    _noninc(pb, n, SUBCH_3D, 0x2390, nw); for (uint32_t k = 0; k < nw; k++) pb[(*n)++] = w[k];
    _m1(pb, n, bind_m, 1U);
}

static void _emit_adv_draw(uint32_t *pb, uint32_t *n, const fermi_adv_draw_t *ad) {
    const fermi_3d_draw_t *d = &ad->base;
    _m1(pb, n, 0x0110, 0);
    _inc(pb, n, SUBCH_3D, 0x2040, 2); pb[(*n)++] = 0x11U; pb[(*n)++] = d->vp_off;
    _m1(pb, n, 0x204C, d->vp_gpr ? d->vp_gpr : 32U);
    _inc(pb, n, SUBCH_3D, 0x2140, 2); pb[(*n)++] = 0x51U; pb[(*n)++] = d->fp_off;
    _m1(pb, n, 0x214C, d->fp_gpr ? d->fp_gpr : 32U);
    _emit_cb(pb, n, VA_CB0_VP, d->vp_cb0, d->vp_cb0_words, 0x2410);
    _emit_cb(pb, n, VA_CB0_FP, d->fp_cb0, d->fp_cb0_words, 0x2490);
    for (uint32_t b = 0; b < 4U; b++) {
        if (ad->vp_ubo_va[b] && ad->vp_ubo_sz[b]) {
            _inc(pb, n, SUBCH_3D, 0x2380, 3); pb[(*n)++] = (ad->vp_ubo_sz[b]+255U)&~255U;
            pb[(*n)++] = (uint32_t)(ad->vp_ubo_va[b]>>32); pb[(*n)++] = (uint32_t)ad->vp_ubo_va[b];
            _m1(pb, n, 0x2410, ((b + 1U) << 4) | 1U);
        }
        if (ad->fp_ubo_va[b] && ad->fp_ubo_sz[b]) {
            _inc(pb, n, SUBCH_3D, 0x2380, 3); pb[(*n)++] = (ad->fp_ubo_sz[b]+255U)&~255U;
            pb[(*n)++] = (uint32_t)(ad->fp_ubo_va[b]>>32); pb[(*n)++] = (uint32_t)ad->fp_ubo_va[b];
            _m1(pb, n, 0x2490, ((b + 1U) << 4) | 1U);
        }
    }
    if (ad->has_tex_units) {
        for (uint32_t u = 0; u < 8U; u++) {
            if (ad->tex_units[u] == 0xFFFFFFFFU) continue;
            _m1(pb, n, 0x2484, (ad->tex_units[u] << 9) | (u << 1) | 1U);
            _m1(pb, n, 0x2480, (ad->tex_units[u] << 12) | (u << 4) | 1U);
        }
    } else { _m1(pb, n, 0x2484, (d->tex_slot << 9) | 1U); _m1(pb, n, 0x2480, (d->tex_slot << 12) | 1U); }
    _m1(pb, n, 0x130C, ad->depth_func ? ad->depth_func : 0x201U);
    _m1(pb, n, 0x12CC, (d->flags & 4U) ? 1U : 0U); _m1(pb, n, 0x12E8, (d->flags & 8U) ? 1U : 0U);
    _inc(pb, n, SUBCH_3D, 0x1918, 3); pb[(*n)++] = (d->flags & 1U) ? 1U : 0U; pb[(*n)++] = 0x0901U; pb[(*n)++] = 0x0405U;
    if (d->flags & 2U) {
        _inc(pb, n, SUBCH_3D, 0x1340, 5);
        pb[(*n)++] = ad->blend_eq_rgb ? ad->blend_eq_rgb : 0x8006U;
        pb[(*n)++] = ad->blend_src_rgb ? ad->blend_src_rgb : 0x4302U;
        pb[(*n)++] = ad->blend_dst_rgb ? ad->blend_dst_rgb : 0x4303U;
        pb[(*n)++] = ad->blend_eq_a ? ad->blend_eq_a : 0x8006U;
        pb[(*n)++] = ad->blend_src_a ? ad->blend_src_a : 0x4001U;
        _inc(pb, n, SUBCH_3D, 0x1358, 3); pb[(*n)++] = ad->blend_dst_a ? ad->blend_dst_a : 0x4303U; pb[(*n)++] = 1; pb[(*n)++] = 1;
    } else { _inc(pb, n, SUBCH_3D, 0x135C, 2); pb[(*n)++] = 0; pb[(*n)++] = 0; }
    uint32_t stride = d->v_stride ? d->v_stride : 64U, prim = ad->prim_type ? ad->prim_type : 4U;
    uint32_t ninst = ad->instances > 1U ? ad->instances : 1U;
    uint64_t ve = d->mesh.v_va + d->mesh.v_bytes - 1U;
    _inc(pb, n, SUBCH_3D, 0x1160, 4);
    for (uint32_t a = 0; a < 4U; a++) pb[(*n)++] = ad->has_vtx_fmt ? ad->vtx_fmt[a] : (0x38200000U | ((a * 16U) << 7));
    _inc(pb, n, SUBCH_3D, 0x1C00, 3);
    pb[(*n)++] = 0x1000U | (stride & 0xFFFU); pb[(*n)++] = (uint32_t)(d->mesh.v_va >> 32); pb[(*n)++] = (uint32_t)d->mesh.v_va;
    _inc(pb, n, SUBCH_3D, 0x1F00, 2); pb[(*n)++] = (uint32_t)(ve >> 32); pb[(*n)++] = (uint32_t)ve;
    for (uint32_t inst = 0; inst < ninst; inst++) {
        uint32_t vbeg = prim | (inst > 0U ? 0x04000000U : 0U);
        if (d->mesh.i_va && d->mesh.i_count > 0) {
            uint64_t ie = d->mesh.i_va + d->mesh.i_bytes - 1U;
            _inc(pb, n, SUBCH_3D, 0x17C8, 5); pb[(*n)++] = (uint32_t)(d->mesh.i_va>>32); pb[(*n)++] = (uint32_t)d->mesh.i_va;
            pb[(*n)++] = (uint32_t)(ie>>32); pb[(*n)++] = (uint32_t)ie; pb[(*n)++] = 2U;
            _m1(pb, n, 0x1618, vbeg); _inc(pb, n, SUBCH_3D, 0x17DC, 2); pb[(*n)++] = ad->first_idx; pb[(*n)++] = d->mesh.i_count; _m1(pb, n, 0x1614, 0);
        } else {
            _m1(pb, n, 0x1618, vbeg); _inc(pb, n, SUBCH_3D, 0x0D74, 2); pb[(*n)++] = d->first_vtx; pb[(*n)++] = d->vtx_count; _m1(pb, n, 0x1614, 0);
        }
    }
}

int fermi_adv_render(fermi_ctx_t *ctx, const fermi_3d_state_t *st, const fermi_adv_pass_t *pass,
                     const fermi_adv_draw_t *draws, uint32_t count, uint64_t *gpu_ns) {
    (void)st;
    uint32_t pb[3600], n = 0;
    _emit_pass_setup(pb, &n, pass);
    for (uint32_t i = 0; i < count && n + 260U < 3580U; i++) _emit_adv_draw(pb, &n, &draws[i]);
    _m1(pb, &n, 0x1534, 0); _m1(pb, &n, 0x15D0, 0); _m1(pb, &n, 0x121C, 1); _m1(pb, &n, 0x1380, 0);
    _m1(pb, &n, 0x1538, 0); _m1(pb, &n, 0x12CC, 0); _inc(pb, &n, SUBCH_3D, 0x135C, 2); pb[n++] = 0; pb[n++] = 0;
    _m1(pb, &n, 0x1918, 0); _m1(pb, &n, 0x1114, 0);
    return fermi_push_raw(ctx, pb, n, gpu_ns);
}

int fermi_adv_detile_rt(fermi_ctx_t *ctx, uint64_t bl_va, uint64_t dst_linear_va,
                        uint32_t w, uint32_t h, uint32_t bpp, uint32_t tile_mode) {
    uint32_t pitch = w * bpp, tm = tile_mode ? tile_mode : fermi_adv_tile_mode(h);
    uint32_t bl_p = (pitch + 63U) & ~63U, pb[48], n = 0;
    _m1(pb, &n, 0x0110, 0);
    _inc(pb, &n, SUBCH_M2MF, 0x0204, 5); pb[n++] = tm; pb[n++] = bl_p; pb[n++] = h; pb[n++] = 1; pb[n++] = 0;
    _inc(pb, &n, SUBCH_M2MF, 0x0318, 1); pb[n++] = pitch;
    _inc(pb, &n, SUBCH_M2MF, 0x030C, 2); pb[n++] = (uint32_t)(bl_va >> 32); pb[n++] = (uint32_t)bl_va;
    _inc(pb, &n, SUBCH_M2MF, 0x0238, 2); pb[n++] = (uint32_t)(dst_linear_va >> 32); pb[n++] = (uint32_t)dst_linear_va;
    _inc(pb, &n, SUBCH_M2MF, 0x0344, 2); pb[n++] = 0; pb[n++] = 0;
    _inc(pb, &n, SUBCH_M2MF, 0x031C, 2); pb[n++] = pitch; pb[n++] = h;
    _inc(pb, &n, SUBCH_M2MF, 0x0300, 1); pb[n++] = 0x00100100U;
    return fermi_push_raw(ctx, pb, n, NULL);
}

int fermi_adv_resolve_msaa4(fermi_ctx_t *ctx, fermi_3d_state_t *st,
                            uint64_t msaa_bl_va, uint64_t dst_bl_va, uint32_t w, uint32_t h) {
    static uint32_t g_rvp = 0, g_rfp = 0;
    static fermi_ctx_t *g_rctx = NULL;
    if (g_rctx != ctx) {
        fsc_prog_t vp, fp;
        const char *vs = "layout(location=0) in vec4 a_pos; layout(location=3) in vec4 a_uv; out vec2 v_uv; void main(){ gl_Position=a_pos; v_uv=a_uv.xy; }";
        const char *fs = "uniform sampler2D u_ms; in vec2 v_uv; out vec4 c; void main(){ c = texture2D(u_ms, v_uv); }";
        if (fsc_compile_glsl(vs, FSC_STAGE_VP, NULL, &vp) != 0 || fsc_compile_glsl(fs, FSC_STAGE_FP, &vp, &fp) != 0) return -1;
        if (fermi_load_code(ctx, vp.bin, vp.bytes, &g_rvp) != 0 || fermi_load_code(ctx, fp.bin, fp.bytes, &g_rfp) != 0) return -1;
        g_rctx = ctx;
    }
    uint32_t slot = 0;
    int rc = fermi_tex_create_rt_view(ctx, st, msaa_bl_va, w*2U, h*2U, fermi_adv_tile_mode(h*2U), 0, 0, 1, &slot);
    if (rc != 0) return rc;
    float qv[4*16] = { -1,-1,0,1, 0,0,1,0, 1,1,1,1, 0,1,0,0,  1,-1,0,1, 0,0,1,0, 1,1,1,1, 1,1,0,0,
                        1, 1,0,1, 0,0,1,0, 1,1,1,1, 1,0,0,0, -1, 1,0,1, 0,0,1,0, 1,1,1,1, 0,0,0,0 };
    uint32_t qi[6] = { 0, 1, 2, 0, 2, 3 };
    fermi_adv_pass_t p; memset(&p, 0, sizeof(p)); p.w = w; p.h = h; p.n_rt = 1; p.rt_va[0] = dst_bl_va;
    fermi_adv_draw_t d; memset(&d, 0, sizeof(d));
    d.base.mesh.v_va = fermi_alloc(ctx, sizeof(qv), 256, 0); d.base.mesh.v_bytes = sizeof(qv);
    d.base.mesh.i_va = fermi_alloc(ctx, sizeof(qi), 256, 0); d.base.mesh.i_bytes = sizeof(qi); d.base.mesh.i_count = 6;
    fermi_write(ctx, d.base.mesh.v_va, qv, sizeof(qv)); fermi_write(ctx, d.base.mesh.i_va, qi, sizeof(qi));
    d.base.vp_off = g_rvp; d.base.vp_gpr = 20; d.base.fp_off = g_rfp; d.base.fp_gpr = 20; d.base.tex_slot = slot; d.base.v_stride = 64;
    rc = fermi_adv_render(ctx, st, &p, &d, 1, NULL);
    fermi_free(ctx, d.base.mesh.v_va); fermi_free(ctx, d.base.mesh.i_va);
    return rc;
}

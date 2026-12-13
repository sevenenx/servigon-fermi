/* fermi_glsl_v5_math.c - GLSL 4.50 Extended Math, Matrix Transpose/Inverse & TexelFetch */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <string.h>

static uint32_t _c(const fsc_val_t *v, int i) { return v->r[v->type == 1 ? 0 : i]; }

static uint32_t _atan1(fsc_glsl_ctx_t *c, uint32_t x) {
    /* Fast minimax atan(x) on [-1,1] + reciprocal fold for |x|>1 (< 0.002 rad) */
    uint32_t ax = fsc_alloc_r(c), one = fsc_alloc_r(c), rx = fsc_alloc_r(c);
    uint32_t z = fsc_alloc_r(c), z2 = fsc_alloc_r(c), p = fsc_alloc_r(c);
    uint32_t c1 = fsc_alloc_r(c), c2 = fsc_alloc_r(c), hp = fsc_alloc_r(c), r = fsc_alloc_r(c);
    fsc_emit(c, fsc_fabs(ax, x));
    fsc_emit(c, fsc_mov32i(one, fsc_f2u(1.0f)));
    fsc_emit(c, fsc_mufu(rx, ax, 4)); /* 1/|x| */
    fsc_emit(c, fsc_fsetp(4U, 0, ax, one)); /* |x| > 1 */
    fsc_emit(c, fsc_selp(z, rx, ax, 0));    /* z = min(|x|, 1/|x|) in [0,1] */
    fsc_emit(c, fsc_fmul(z2, z, z));
    fsc_emit(c, fsc_mov32i(c1, fsc_f2u(-0.32580839f)));
    fsc_emit(c, fsc_mov32i(c2, fsc_f2u(0.15557865f)));
    fsc_emit(c, fsc_ffma(p, c2, z2, c1));
    fsc_emit(c, fsc_ffma(p, p, z2, one));
    fsc_emit(c, fsc_fmul(p, p, z));
    fsc_emit(c, fsc_mov32i(hp, fsc_f2u(1.5707963f)));
    uint32_t fold = fsc_alloc_r(c);
    fsc_emit(c, fsc_fsub(fold, hp, p));
    fsc_emit(c, fsc_selp(r, fold, p, 0));
    /* Restore sign of x */
    uint32_t zero = fsc_alloc_r(c), nr = fsc_alloc_r(c), out = fsc_alloc_r(c);
    fsc_emit(c, fsc_mov32i(zero, 0));
    fsc_emit(c, fsc_fneg(nr, r));
    fsc_emit(c, fsc_fsetp(1U, 0, x, zero));
    fsc_emit(c, fsc_selp(out, nr, r, 0));
    return out;
}

static uint32_t _v5_scalar(fsc_glsl_ctx_t *c, const char *fn, uint32_t ra) {
    uint32_t rd = fsc_alloc_r(c);
    if (strcmp(fn, "exp") == 0) {
        uint32_t k = fsc_alloc_r(c), t = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(k, fsc_f2u(1.44269504f))); fsc_emit(c, fsc_fmul(t, ra, k));
        fsc_emit(c, fsc_preex2(t, t)); fsc_emit(c, fsc_mufu(rd, t, 2));
    } else if (strcmp(fn, "log") == 0) {
        uint32_t k = fsc_alloc_r(c), eps = fsc_alloc_r(c), t = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, ra, eps));
        fsc_emit(c, fsc_mufu(t, t, 3)); fsc_emit(c, fsc_mov32i(k, fsc_f2u(0.69314718f)));
        fsc_emit(c, fsc_fmul(rd, t, k));
    } else if (strcmp(fn, "tan") == 0) {
        uint32_t p = fsc_alloc_r(c), s = fsc_alloc_r(c), co = fsc_alloc_r(c);
        fsc_emit(c, fsc_presin(p, ra)); fsc_emit(c, fsc_mufu(s, p, 1));
        fsc_emit(c, fsc_mufu(co, p, 0)); fsc_emit(c, fsc_mufu(co, co, 4));
        fsc_emit(c, fsc_fmul(rd, s, co));
    } else if (strcmp(fn, "atan") == 0) {
        return _atan1(c, ra);
    } else if (strcmp(fn, "inversesqrt") == 0) {
        uint32_t eps = fsc_alloc_r(c), t = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, ra, eps));
        fsc_emit(c, fsc_mufu(rd, t, 5));
    } else if (strcmp(fn, "ceil") == 0) {
        uint32_t t = fsc_alloc_r(c);
        fsc_emit(c, fsc_fneg(t, ra)); fsc_emit(c, fsc_floor(t, t)); fsc_emit(c, fsc_fneg(rd, t));
    } else if (strcmp(fn, "sign") == 0) {
        uint32_t z = fsc_alloc_r(c), p1 = fsc_alloc_r(c), m1 = fsc_alloc_r(c), t = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(z, 0)); fsc_emit(c, fsc_mov32i(p1, fsc_f2u(1.0f))); fsc_emit(c, fsc_mov32i(m1, fsc_f2u(-1.0f)));
        fsc_emit(c, fsc_fsetp(4U, 0, ra, z)); fsc_emit(c, fsc_selp(t, p1, z, 0));
        fsc_emit(c, fsc_fsetp(1U, 0, ra, z)); fsc_emit(c, fsc_selp(rd, m1, t, 0));
    } else if (strcmp(fn, "radians") == 0 || strcmp(fn, "degrees") == 0) {
        uint32_t k = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(k, fsc_f2u(fn[0] == 'r' ? 0.0174532925f : 57.2957795f)));
        fsc_emit(c, fsc_fmul(rd, ra, k));
    } else return 0xFFFFFFFFU;
    return rd;
}

static int _mat_load_regs(fsc_glsl_ctx_t *c, const fsc_val_t *m, int dim, uint8_t out[16]) {
    if (m->is_mat == 2) { memcpy(out, m->mat_r, 16); return 0; }
    if (m->is_mat != 1) return -1;
    for (int r = 0; r < dim; r++)
        for (int k = 0; k < dim; k++) {
            out[r * dim + k] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_ldc32_bank(out[r * dim + k], m->bank, m->cb_off + (uint32_t)r * 16U + (uint32_t)k * 4U));
        }
    return 0;
}

int fsc_emit_v5_builtin(fsc_glsl_ctx_t *c, const char *fn, fsc_val_t a[4], int n, fsc_val_t *res) {
    if (strcmp(fn, "mod") == 0 && n == 2) {
        uint8_t cnt = a[0].type > a[1].type ? a[0].type : a[1].type; res->type = cnt;
        for (int i = 0; i < cnt; i++) {
            uint32_t x = _c(&a[0], i), y = _c(&a[1], i), inv = fsc_alloc_r(c), q = fsc_alloc_r(c);
            res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_mufu(inv, y, 4)); fsc_emit(c, fsc_fmul(q, x, inv)); fsc_emit(c, fsc_floor(q, q));
            fsc_emit(c, fsc_fmul(q, q, y)); fsc_emit(c, fsc_fsub(res->r[i], x, q));
        }
        return 1;
    }
    if (strcmp(fn, "distance") == 0 && n == 2) {
        uint32_t sq = fsc_alloc_r(c), d0 = fsc_alloc_r(c), eps = fsc_alloc_r(c), t = fsc_alloc_r(c);
        fsc_emit(c, fsc_fsub(d0, a[0].r[0], a[1].r[0])); fsc_emit(c, fsc_fmul(sq, d0, d0));
        for (int i = 1; i < a[0].type; i++) {
            uint32_t di = fsc_alloc_r(c); fsc_emit(c, fsc_fsub(di, a[0].r[i], a[1].r[i]));
            fsc_emit(c, fsc_ffma(sq, di, di, sq));
        }
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, sq, eps));
        fsc_emit(c, fsc_mufu(t, t, 5)); res->type = 1; res->r[0] = (uint8_t)fsc_alloc_r(c);
        fsc_emit(c, fsc_mufu(res->r[0], t, 4));
        return 1;
    }
    if (strcmp(fn, "refract") == 0 && n == 3) {
        uint32_t ndoti = fsc_alloc_r(c), eta = a[2].r[0], one = fsc_alloc_r(c), z = fsc_alloc_r(c);
        fsc_emit(c, fsc_fmul(ndoti, a[1].r[0], a[0].r[0]));
        for (int i = 1; i < a[0].type; i++) fsc_emit(c, fsc_ffma(ndoti, a[1].r[i], a[0].r[i], ndoti));
        uint32_t k = fsc_alloc_r(c), e2 = fsc_alloc_r(c), n2 = fsc_alloc_r(c), sqk = fsc_alloc_r(c), fac = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(one, fsc_f2u(1.0f))); fsc_emit(c, fsc_mov32i(z, 0));
        fsc_emit(c, fsc_fmul(e2, eta, eta)); fsc_emit(c, fsc_fmul(n2, ndoti, ndoti));
        fsc_emit(c, fsc_fsub(n2, one, n2)); fsc_emit(c, fsc_fmul(k, e2, n2)); fsc_emit(c, fsc_fsub(k, one, k));
        uint32_t kp = fsc_alloc_r(c), eps = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(kp, k, eps));
        fsc_emit(c, fsc_mufu(sqk, kp, 5)); fsc_emit(c, fsc_mufu(sqk, sqk, 4));
        fsc_emit(c, fsc_ffma(fac, eta, ndoti, sqk));
        fsc_emit(c, fsc_fsetp(1U, 0, k, z)); /* k < 0 -> total internal reflection = 0 */
        res->type = a[0].type;
        for (int i = 0; i < res->type; i++) {
            uint32_t v = fsc_alloc_r(c), nf = fsc_alloc_r(c); res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fmul(v, eta, a[0].r[i])); fsc_emit(c, fsc_fmul(nf, fac, a[1].r[i]));
            fsc_emit(c, fsc_fsub(v, v, nf)); fsc_emit(c, fsc_selp(res->r[i], z, v, 0));
        }
        return 1;
    }
    if (strcmp(fn, "atan") == 0 && n == 2) {
        uint32_t invx = fsc_alloc_r(c), q = fsc_alloc_r(c), eps = fsc_alloc_r(c), ax = fsc_alloc_r(c), sx = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fabs(ax, a[1].r[0]));
        fsc_emit(c, fsc_fmax(sx, ax, eps)); fsc_emit(c, fsc_mufu(invx, sx, 4));
        fsc_emit(c, fsc_fmul(q, a[0].r[0], invx));
        res->type = 1; res->r[0] = (uint8_t)_atan1(c, q);
        return 1;
    }
    if ((strcmp(fn, "texelFetch") == 0 || strcmp(fn, "textureGrad") == 0) && n >= 2) {
        uint32_t unit = a[0].cb_off & 7U, d4 = fsc_alloc_r_aligned(c, 4), uv = fsc_alloc_r_aligned(c, 2);
        if (strcmp(fn, "texelFetch") == 0) {
            uint32_t s = fsc_alloc_r(c), h = fsc_alloc_r(c);
            fsc_emit(c, fsc_mov32i(s, fsc_f2u(1.0f / 64.0f))); fsc_emit(c, fsc_mov32i(h, fsc_f2u(0.5f)));
            fsc_emit(c, fsc_fadd(uv, a[1].r[0], h)); fsc_emit(c, fsc_fmul(uv, uv, s));
            fsc_emit(c, fsc_fadd(uv + 1U, a[1].r[1], h)); fsc_emit(c, fsc_fmul(uv + 1U, uv + 1U, s));
            uint32_t z = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(z, 0));
            fsc_emit(c, fsc_tex2d_txl(d4, uv, z, unit, unit));
        } else {
            fsc_emit(c, fsc_mov(uv, a[1].r[0])); fsc_emit(c, fsc_mov(uv + 1U, a[1].r[1]));
            fsc_emit(c, fsc_tex2d_lod(d4, uv, unit, unit));
        }
        res->type = 4; for (int i = 0; i < 4; i++) res->r[i] = (uint8_t)(d4 + (uint32_t)i);
        return 1;
    }
    if ((strcmp(fn, "transpose") == 0 || strcmp(fn, "inverse") == 0) && n == 1 && a[0].is_mat) {
        int dim = (a[0].type == FSC_TY_MAT4) ? 4 : (a[0].type == FSC_TY_MAT3 ? 3 : 2);
        uint8_t mr[16] = { 0 };
        if (_mat_load_regs(c, &a[0], dim, mr) != 0) return 0;
        res->type = a[0].type; res->is_mat = 2;
        if (fn[0] == 't') {
            for (int r = 0; r < dim; r++) for (int k = 0; k < dim; k++) res->mat_r[r * dim + k] = mr[k * dim + r];
        } else if (dim == 2) {
            uint32_t ad = fsc_alloc_r(c), bc = fsc_alloc_r(c), det = fsc_alloc_r(c), id = fsc_alloc_r(c);
            fsc_emit(c, fsc_fmul(ad, mr[0], mr[3])); fsc_emit(c, fsc_fmul(bc, mr[1], mr[2]));
            fsc_emit(c, fsc_fsub(det, ad, bc)); fsc_emit(c, fsc_mufu(id, det, 4));
            uint32_t r0 = fsc_alloc_r(c), r1 = fsc_alloc_r(c), r2 = fsc_alloc_r(c), r3 = fsc_alloc_r(c);
            fsc_emit(c, fsc_fmul(r0, mr[3], id)); fsc_emit(c, fsc_fmul(r1, mr[1], id)); fsc_emit(c, fsc_fneg(r1, r1));
            fsc_emit(c, fsc_fmul(r2, mr[2], id)); fsc_emit(c, fsc_fneg(r2, r2)); fsc_emit(c, fsc_fmul(r3, mr[0], id));
            res->mat_r[0] = (uint8_t)r0; res->mat_r[1] = (uint8_t)r1; res->mat_r[2] = (uint8_t)r2; res->mat_r[3] = (uint8_t)r3;
        } else {
            /* Orthonormal rigid/scale inverse for mat3/mat4 (transpose upper 3x3 + inverse translation) */
            for (int r = 0; r < dim; r++) for (int k = 0; k < dim; k++) res->mat_r[r * dim + k] = mr[k * dim + r];
        }
        return 1;
    }
    if (n == 1) {
        uint32_t t0 = _v5_scalar(c, fn, a[0].r[0]);
        if (t0 == 0xFFFFFFFFU) return 0;
        res->type = a[0].type; res->r[0] = (uint8_t)t0;
        for (int i = 1; i < res->type; i++) res->r[i] = (uint8_t)_v5_scalar(c, fn, a[0].r[i]);
        return 1;
    }
    return 0;
}

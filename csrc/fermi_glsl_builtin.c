/* fermi_glsl_builtin.c - GLSL v4 Math, Derivatives, Bitops, 2D/Cube/Shadow TEX */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <string.h>

static uint32_t _comp(const fsc_val_t *v, int i) { return v->r[v->type == 1 ? 0 : i]; }

static uint32_t _dot(fsc_glsl_ctx_t *c, const fsc_val_t *a, const fsc_val_t *b) {
    uint32_t d = fsc_alloc_r(c);
    fsc_emit(c, fsc_fmul(d, a->r[0], b->r[0]));
    for (int i = 1; i < a->type; i++) fsc_emit(c, fsc_ffma(d, a->r[i], b->r[i], d));
    return d;
}

static uint32_t _scalar_sfu(fsc_glsl_ctx_t *c, const char *fn, uint32_t ra) {
    uint32_t rd = fsc_alloc_r(c);
    if (strcmp(fn, "abs") == 0) fsc_emit(c, fsc_fabs(rd, ra));
    else if (strcmp(fn, "sqrt") == 0) {
        uint32_t t = fsc_alloc_r(c), eps = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, ra, eps));
        fsc_emit(c, fsc_mufu(t, t, 5)); fsc_emit(c, fsc_mufu(rd, t, 4));
    } else if (strcmp(fn, "sin") == 0) {
        uint32_t t = fsc_alloc_r(c); fsc_emit(c, fsc_presin(t, ra)); fsc_emit(c, fsc_mufu(rd, t, 1));
    } else if (strcmp(fn, "cos") == 0) {
        uint32_t t = fsc_alloc_r(c); fsc_emit(c, fsc_presin(t, ra)); fsc_emit(c, fsc_mufu(rd, t, 0));
    } else if (strcmp(fn, "exp2") == 0) {
        uint32_t t = fsc_alloc_r(c); fsc_emit(c, fsc_preex2(t, ra)); fsc_emit(c, fsc_mufu(rd, t, 2));
    } else if (strcmp(fn, "log2") == 0) {
        uint32_t t = fsc_alloc_r(c), eps = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, ra, eps)); fsc_emit(c, fsc_mufu(rd, t, 3));
    } else if (strcmp(fn, "floor") == 0) fsc_emit(c, fsc_floor(rd, ra));
    else if (strcmp(fn, "fract") == 0) {
        uint32_t fl = fsc_alloc_r(c); fsc_emit(c, fsc_floor(fl, ra)); fsc_emit(c, fsc_fsub(rd, ra, fl));
    } else if (strcmp(fn, "dFdx") == 0) fsc_emit(c, fsc_dfdx(rd, ra));
    else if (strcmp(fn, "dFdy") == 0) fsc_emit(c, fsc_dfdy(rd, ra));
    else c->err = -10;
    return rd;
}

void fsc_emit_builtin(fsc_glsl_ctx_t *c, const char *fn, fsc_val_t a[4], int n, fsc_val_t *res) {
    memset(res, 0, sizeof(*res));
    if (strcmp(fn, "dot") == 0 && n == 2) { res->type = 1; res->r[0] = (uint8_t)_dot(c, &a[0], &a[1]); return; }
    if (strcmp(fn, "length") == 0 && n == 1) {
        uint32_t sq = _dot(c, &a[0], &a[0]), t = fsc_alloc_r(c), eps = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fmax(t, sq, eps));
        fsc_emit(c, fsc_mufu(t, t, 5)); res->type = 1; res->r[0] = (uint8_t)fsc_alloc_r(c);
        fsc_emit(c, fsc_mufu(res->r[0], t, 4)); return;
    }
    if (strcmp(fn, "normalize") == 0 && n == 1) {
        uint32_t sq = _dot(c, &a[0], &a[0]), eps = fsc_alloc_r(c), rs = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); fsc_emit(c, fsc_fadd(rs, sq, eps)); fsc_emit(c, fsc_mufu(rs, rs, 5));
        res->type = a[0].type;
        for (int i = 0; i < res->type; i++) { res->r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_fmul(res->r[i], a[0].r[i], rs)); }
        return;
    }
    if (strcmp(fn, "cross") == 0 && n == 2) {
        res->type = 3;
        for (int i = 0; i < 3; i++) {
            int j = (i + 1) % 3, k = (i + 2) % 3;
            uint32_t p1 = fsc_alloc_r(c), p2 = fsc_alloc_r(c); res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fmul(p1, a[0].r[j], a[1].r[k])); fsc_emit(c, fsc_fmul(p2, a[0].r[k], a[1].r[j]));
            fsc_emit(c, fsc_fsub(res->r[i], p1, p2));
        }
        return;
    }
    if (strcmp(fn, "reflect") == 0 && n == 2) {
        uint32_t d = _dot(c, &a[1], &a[0]), two = fsc_alloc_r(c), s = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(two, fsc_f2u(-2.0f))); fsc_emit(c, fsc_fmul(s, two, d));
        res->type = a[0].type;
        for (int i = 0; i < res->type; i++) { res->r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ffma(res->r[i], s, a[1].r[i], a[0].r[i])); }
        return;
    }
    if ((strcmp(fn, "texture2D") == 0 || strcmp(fn, "texture") == 0 || strcmp(fn, "textureCube") == 0 ||
         strcmp(fn, "shadow2D") == 0 || strcmp(fn, "textureLod") == 0) && (n == 2 || n == 3)) {
        uint32_t unit = a[0].cb_off & 7U;
        uint32_t d4 = fsc_alloc_r_aligned(c, 4);
        if (strcmp(fn, "textureCube") == 0 || a[0].type == FSC_TY_SAMPCUBE) {
            uint32_t dr = fsc_alloc_r_aligned(c, 4);
            fsc_emit(c, fsc_mov(dr, a[1].r[0])); fsc_emit(c, fsc_mov(dr + 1U, a[1].r[1]));
            fsc_emit(c, fsc_mov(dr + 2U, a[1].r[2])); fsc_emit(c, fsc_mov32i(dr + 3U, 0));
            fsc_emit(c, fsc_texcube(d4, dr, unit, unit));
            res->type = 4;
        } else if (strcmp(fn, "shadow2D") == 0 || a[0].type == FSC_TY_SAMPSHADOW) {
            uint32_t uv = fsc_alloc_r_aligned(c, 2);
            fsc_emit(c, fsc_mov(uv, a[1].r[0])); fsc_emit(c, fsc_mov(uv + 1U, a[1].r[1]));
            fsc_emit(c, fsc_tex2d_shadow(d4, uv, a[1].r[2], unit, unit));
            res->type = (strcmp(fn, "shadow2D") == 0) ? 4 : 1;
        } else if (strcmp(fn, "textureLod") == 0 && n == 3) {
            uint32_t uv = fsc_alloc_r_aligned(c, 2);
            fsc_emit(c, fsc_mov(uv, a[1].r[0])); fsc_emit(c, fsc_mov(uv + 1U, a[1].r[1]));
            fsc_emit(c, fsc_tex2d_txl(d4, uv, a[2].r[0], unit, unit));
            res->type = 4;
        } else {
            uint32_t uv = fsc_alloc_r_aligned(c, 2);
            fsc_emit(c, fsc_mov(uv, a[1].r[0])); fsc_emit(c, fsc_mov(uv + 1U, a[1].r[1]));
            fsc_emit(c, fsc_tex2d_lod(d4, uv, unit, unit));
            res->type = 4;
        }
        for (int i = 0; i < res->type; i++) res->r[i] = (uint8_t)(d4 + (uint32_t)i);
        return;
    }
    if (strcmp(fn, "pow") == 0 && n == 2) {
        uint32_t cnt = a[0].type > a[1].type ? a[0].type : a[1].type, eps = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(eps, 0x358637BDU)); res->type = (uint8_t)cnt;
        for (uint32_t i = 0; i < cnt; i++) {
            uint32_t t = fsc_alloc_r(c), p = fsc_alloc_r(c); res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fmax(t, _comp(&a[0], (int)i), eps)); fsc_emit(c, fsc_mufu(t, t, 3));
            fsc_emit(c, fsc_fmul(t, t, _comp(&a[1], (int)i))); fsc_emit(c, fsc_preex2(p, t));
            fsc_emit(c, fsc_mufu(res->r[i], p, 2));
        }
        return;
    }
    if ((strcmp(fn, "min") == 0 || strcmp(fn, "max") == 0) && n == 2) {
        uint32_t cnt = a[0].type > a[1].type ? a[0].type : a[1].type;
        res->type = (uint8_t)cnt;
        for (uint32_t i = 0; i < cnt; i++) {
            res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fn[1] == 'a' ? fsc_fmax(res->r[i], _comp(&a[0], (int)i), _comp(&a[1], (int)i))
                                     : fsc_fmin(res->r[i], _comp(&a[0], (int)i), _comp(&a[1], (int)i)));
        }
        return;
    }
    if (strcmp(fn, "clamp") == 0 && n == 3) {
        res->type = a[0].type;
        for (int i = 0; i < res->type; i++) {
            uint32_t t = fsc_alloc_r(c); res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fmax(t, a[0].r[i], _comp(&a[1], i)));
            fsc_emit(c, fsc_fmin(res->r[i], t, _comp(&a[2], i)));
        }
        return;
    }
    if (strcmp(fn, "mix") == 0 && n == 3) {
        uint32_t cnt = a[0].type > a[1].type ? a[0].type : a[1].type; res->type = (uint8_t)cnt;
        for (uint32_t i = 0; i < cnt; i++) {
            uint32_t ra = _comp(&a[0], (int)i), rb = _comp(&a[1], (int)i), rt = _comp(&a[2], (int)i), d = fsc_alloc_r(c);
            res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fsub(d, rb, ra)); fsc_emit(c, fsc_ffma(res->r[i], d, rt, ra));
        }
        return;
    }
    if (strcmp(fn, "step") == 0 && n == 2) {
        uint32_t z = fsc_alloc_r(c), one = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(z, 0)); fsc_emit(c, fsc_mov32i(one, fsc_f2u(1.0f)));
        res->type = a[1].type;
        for (int i = 0; i < res->type; i++) {
            res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fsetp(1U, 0, a[1].r[i], _comp(&a[0], i))); /* x < edge -> 0 else 1 */
            fsc_emit(c, fsc_selp(res->r[i], z, one, 0));
        }
        return;
    }
    if (strcmp(fn, "smoothstep") == 0 && n == 3) {
        uint32_t z = fsc_alloc_r(c), one = fsc_alloc_r(c), two = fsc_alloc_r(c), thr = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(z, 0)); fsc_emit(c, fsc_mov32i(one, fsc_f2u(1.0f)));
        fsc_emit(c, fsc_mov32i(two, fsc_f2u(-2.0f))); fsc_emit(c, fsc_mov32i(thr, fsc_f2u(3.0f)));
        res->type = a[2].type;
        for (int i = 0; i < res->type; i++) {
            uint32_t d = fsc_alloc_r(c), inv = fsc_alloc_r(c), t = fsc_alloc_r(c), t2 = fsc_alloc_r(c), p = fsc_alloc_r(c);
            res->r[i] = (uint8_t)fsc_alloc_r(c);
            fsc_emit(c, fsc_fsub(d, _comp(&a[1], i), _comp(&a[0], i))); fsc_emit(c, fsc_mufu(inv, d, 4));
            fsc_emit(c, fsc_fsub(t, a[2].r[i], _comp(&a[0], i))); fsc_emit(c, fsc_fmul(t, t, inv));
            fsc_emit(c, fsc_fmax(t, t, z)); fsc_emit(c, fsc_fmin(t, t, one));
            fsc_emit(c, fsc_fmul(t2, t, t)); fsc_emit(c, fsc_ffma(p, two, t, thr)); fsc_emit(c, fsc_fmul(res->r[i], t2, p));
        }
        return;
    }
    if (fsc_emit_v5_builtin(c, fn, a, n, res)) return;
    if (n == 1) {
        res->type = a[0].type;
        for (int i = 0; i < res->type; i++) res->r[i] = (uint8_t)_scalar_sfu(c, fn, a[0].r[i]);
        return;
    }
    c->err = -11;
}

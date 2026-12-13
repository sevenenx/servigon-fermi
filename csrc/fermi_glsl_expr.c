/* fermi_glsl_expr.c - Recursive-Descent GLSL 4.50 Expressions, Arrays, Structs & Fns */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <stdio.h>
#include <string.h>

static int _swiz_idx(char ch) {
    if (ch == 'x' || ch == 'r' || ch == 's') return 0; else if (ch == 'y' || ch == 'g' || ch == 't') return 1;
    if (ch == 'z' || ch == 'b' || ch == 'p') return 2; else if (ch == 'w' || ch == 'a' || ch == 'q') return 3;
    return -1;
}
static fsc_val_t _make_const(fsc_glsl_ctx_t *c, float v) {
    fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = 1;
    r.r[0] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(r.r[0], fsc_f2u(v)));
    return r;
}

static fsc_val_t _load_ssbo_elem(fsc_glsl_ctx_t *c, fsc_var_t *v, fsc_val_t idx) {
    fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = v->type;
    uint32_t ii = fsc_alloc_r(c), lo = fsc_alloc_r(c), hi = fsc_alloc_r(c), sh = (v->type == 4) ? 4U : (v->type == 2 ? 3U : 2U);
    fsc_emit(c, fsc_f2i_s32(ii, idx.r[0])); fsc_emit(c, fsc_shl(lo, ii, sh)); fsc_emit(c, fsc_shr(hi, ii, 32U - sh));
    fsc_emit(c, fsc_ldc64(4, (uint32_t)v->slot * 8U)); fsc_emit(c, fsc_iadd_cc(4, 4, lo)); fsc_emit(c, fsc_iadd_x(5, 5, hi));
    for (int k = 0; k < v->type; k++) {
        if (k > 0) { uint32_t f4 = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(f4, 4U)); fsc_emit(c, fsc_iadd_cc(4, 4, f4)); fsc_emit(c, fsc_iadd_x(5, 5, FSC_RZ)); }
        r.r[k] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ld32(r.r[k], 4));
    }
    return r;
}

static fsc_val_t _load_unif_arr(fsc_glsl_ctx_t *c, fsc_var_t *v, int is_c, int ci, fsc_val_t idx) {
    fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = v->type;
    uint32_t estr = (v->type == FSC_TY_MAT4) ? 64U : (v->type == FSC_TY_MAT3 ? 48U : (v->type == FSC_TY_MAT2 ? 32U : 16U));
    if (is_c) {
        uint16_t off = (uint16_t)(v->slot + (uint32_t)ci * estr);
        if (v->type >= FSC_TY_MAT2) { r.cb_off = off; r.bank = v->bank; r.is_mat = 1; return r; }
        for (int i = 0; i < v->type; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ldc32_bank(r.r[i], v->bank, off + (uint32_t)i * 4U)); }
        return r;
    }
    int n = v->arr_len > 8 ? 8 : (int)v->arr_len; uint32_t kv = fsc_alloc_r(c), tmp = fsc_alloc_r(c);
    if (v->type >= FSC_TY_MAT2) {
        int dim = (v->type == FSC_TY_MAT4) ? 4 : (v->type == FSC_TY_MAT3 ? 3 : 2); r.is_mat = 2;
        for (int e = 0; e < dim * dim; e++) r.mat_r[e] = (uint8_t)fsc_alloc_r(c);
        for (int k = 0; k < n; k++) {
            uint16_t off = (uint16_t)(v->slot + (uint32_t)k * estr);
            if (k > 0) { fsc_emit(c, fsc_mov32i(kv, fsc_f2u((float)k))); fsc_emit(c, fsc_fsetp(2U, 0, idx.r[0], kv)); }
            for (int row = 0; row < dim; row++) for (int col = 0; col < dim; col++) {
                uint32_t d = r.mat_r[row * dim + col];
                fsc_emit(c, fsc_ldc32_bank(k == 0 ? d : tmp, v->bank, off + (uint32_t)row * 16U + (uint32_t)col * 4U));
                if (k > 0) fsc_emit(c, fsc_selp(d, tmp, d, 0));
            }
        }
        return r;
    }
    for (int i = 0; i < v->type; i++) r.r[i] = (uint8_t)fsc_alloc_r(c);
    for (int k = 0; k < n; k++) {
        uint16_t off = (uint16_t)(v->slot + (uint32_t)k * estr);
        if (k > 0) { fsc_emit(c, fsc_mov32i(kv, fsc_f2u((float)k))); fsc_emit(c, fsc_fsetp(2U, 0, idx.r[0], kv)); }
        for (int i = 0; i < v->type; i++) { fsc_emit(c, fsc_ldc32_bank(k == 0 ? r.r[i] : tmp, v->bank, off + (uint32_t)i * 4U)); if (k > 0) fsc_emit(c, fsc_selp(r.r[i], tmp, r.r[i], 0)); }
    }
    return r;
}

static fsc_val_t _parse_primary(fsc_glsl_ctx_t *c) {
    fsc_val_t r; memset(&r, 0, sizeof(r));
    if (c->tok == FT_NUM) { float v = c->num; fsc_lex_next(c); return _make_const(c, v); }
    if (c->tok == FT_LPAR) { fsc_lex_next(c); r = fsc_parse_expr(c); if (c->tok == FT_RPAR) fsc_lex_next(c); else c->err = -20; return r; }
    if (c->tok != FT_ID) { c->err = -23; return _make_const(c, 0.0f); }
    char name[64]; memcpy(name, c->id, sizeof(name)); fsc_lex_next(c);
    if (c->tok == FT_LPAR) {
        fsc_lex_next(c); fsc_val_t args[6]; char an[6][32]; int na = 0; memset(an, 0, sizeof(an));
        if (c->tok != FT_RPAR) while (na < 6 && !c->err) { if (c->tok == FT_ID) snprintf(an[na], 32, "%.31s", c->id); args[na++] = fsc_parse_expr(c); if (c->tok == FT_COMMA) fsc_lex_next(c); else break; }
        if (c->tok == FT_RPAR) fsc_lex_next(c); else c->err = -21;
        int ty = fsc_parse_type(name);
        if (ty >= 1 && ty <= 4) {
            r.type = (uint8_t)ty;
            if (na == 1 && args[0].type == 1) { for (int i = 0; i < ty; i++) r.r[i] = args[0].r[0]; }
            else { int k = 0; for (int a = 0; a < na && k < ty; a++) for (int j = 0; j < args[a].type && k < ty; j++) r.r[k++] = args[a].r[j]; while (k < ty) r.r[k++] = (uint8_t)FSC_RZ; }
            return r;
        }
        if (ty == FSC_TY_MAT2 || ty == FSC_TY_MAT3 || ty == FSC_TY_MAT4) {
            int dim = (ty == FSC_TY_MAT4) ? 4 : (ty == FSC_TY_MAT3 ? 3 : 2), k = 0; r.type = (uint8_t)ty; r.is_mat = 2;
            for (int a = 0; a < na && k < dim * dim; a++) for (int j = 0; j < args[a].type && k < dim * dim; j++) r.mat_r[k++] = args[a].r[j];
            return r;
        }
        if (fsc_v5_call_fn(c, name, args, an, na, &r)) return r;
        fsc_emit_builtin(c, name, args, na, &r); return r;
    }
    if (strcmp(name, "true") == 0 || strcmp(name, "false") == 0) return _make_const(c, name[0] == 't' ? 1.0f : 0.0f);
    if (strcmp(name, "gl_FragCoord") == 0) { c->out->uses_fragcoord = 1; r.type = 4; for (int i = 0; i < 4; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ipa_pass(r.r[i], 0x070U + (uint32_t)i * 4U)); } return r; }
    if (strcmp(name, "gl_InstanceID") == 0 || strcmp(name, "gl_VertexID") == 0) { uint32_t raw = fsc_alloc_r(c); r.type = 1; r.r[0] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ald32(raw, name[3] == 'I' ? 0x2F8U : 0x2F4U)); fsc_emit(c, fsc_i2f_s32(r.r[0], raw)); return r; }
    if (strcmp(name, "gl_GlobalInvocationID") == 0 || strcmp(name, "gl_LocalInvocationID") == 0 || strcmp(name, "gl_WorkGroupID") == 0) { r.type = 3; r.r[0] = (name[3] == 'G') ? 6 : (name[3] == 'L' ? 7 : 8); r.r[1] = r.r[2] = (uint8_t)FSC_RZ; return r; }
    if (c->tok == FT_DOT) {
        const char *sp = c->p; int st = c->tok; char sid[64]; memcpy(sid, c->id, sizeof(sid)); fsc_lex_next(c);
        if (c->tok == FT_ID) {
            char fn[32]; snprintf(fn, sizeof(fn), "%.14s$%.14s", name, c->id);
            fsc_var_t *sv = fsc_find_var(c, fn);
            if (sv) { fsc_lex_next(c); r.type = sv->type; for (int i = 0; i < sv->type; i++) r.r[i] = sv->regs[i]; return r; }
        }
        c->p = sp; c->tok = st; memcpy(c->id, sid, sizeof(sid));
    }
    fsc_var_t *v = fsc_find_var(c, name);
    if (!v && c->tok == FT_LBRK) {
        fsc_lex_next(c); int is_c = (c->tok == FT_NUM), ci = (int)c->num; fsc_val_t iv = fsc_parse_expr(c);
        if (c->tok == FT_RBRK) fsc_lex_next(c);
        char an[32]; snprintf(an, sizeof(an), "%.24s$%d", name, is_c ? ci : 0); fsc_var_t *av = fsc_find_var(c, an);
        if (!av) { c->err = -22; return _make_const(c, 0.0f); }
        r.type = av->type;
        if (is_c) { for (int i = 0; i < av->type; i++) r.r[i] = av->regs[i]; return r; }
        for (int i = 0; i < av->type; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_mov(r.r[i], av->regs[i])); }
        uint32_t kv = fsc_alloc_r(c);
        for (int k = 1; k < 16; k++) {
            snprintf(an, sizeof(an), "%.24s$%d", name, k); av = fsc_find_var(c, an); if (!av) break;
            fsc_emit(c, fsc_mov32i(kv, fsc_f2u((float)k))); fsc_emit(c, fsc_fsetp(2U, 0, iv.r[0], kv));
            for (int i = 0; i < av->type; i++) fsc_emit(c, fsc_selp(r.r[i], av->regs[i], r.r[i], 0));
        }
        return r;
    }
    if (!v) { c->err = -22; return _make_const(c, 0.0f); }
    if (v->kind == FSC_VK_SSBO && c->tok == FT_LBRK) { fsc_lex_next(c); fsc_val_t iv = fsc_parse_expr(c); if (c->tok == FT_RBRK) fsc_lex_next(c); return _load_ssbo_elem(c, v, iv); }
    if (v->kind == FSC_VK_UNIF && v->arr_len > 0 && c->tok == FT_LBRK) { fsc_lex_next(c); int is_c = (c->tok == FT_NUM), ci = (int)c->num; fsc_val_t iv = fsc_parse_expr(c); if (c->tok == FT_RBRK) fsc_lex_next(c); return _load_unif_arr(c, v, is_c, ci, iv); }
    if (v->kind == FSC_VK_SAMP) { r.type = v->type; r.cb_off = v->slot; return r; }
    if (v->kind == FSC_VK_UNIF) {
        if (v->type >= FSC_TY_MAT2) { r.type = v->type; r.cb_off = v->slot; r.bank = v->bank; r.is_mat = 1; return r; }
        r.type = v->type; for (int i = 0; i < v->type; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ldc32_bank(r.r[i], v->bank, v->slot + (uint32_t)i * 4U)); }
        return r;
    }
    r.type = v->type;
    if (v->type == FSC_TY_MAT2) { r.is_mat = 2; memcpy(r.mat_r, v->regs, 4); return r; }
    for (int i = 0; i < v->type; i++) { r.r[i] = v->regs[i]; }
    return r;
}

static fsc_val_t _parse_postfix(fsc_glsl_ctx_t *c) {
    fsc_val_t v = _parse_primary(c);
    while (c->tok == FT_DOT && !c->err) {
        fsc_lex_next(c); if (c->tok != FT_ID) { c->err = -24; break; }
        fsc_val_t s; memset(&s, 0, sizeof(s)); size_t len = strlen(c->id);
        if (len == 0 || len > 4) { c->err = -24; break; }
        s.type = (uint8_t)len;
        for (size_t i = 0; i < len; i++) { int idx = _swiz_idx(c->id[i]); if (idx < 0 || idx >= v.type) { c->err = -24; idx = 0; } s.r[i] = v.r[idx]; }
        fsc_lex_next(c); v = s;
    }
    return v;
}
static fsc_val_t _parse_unary(fsc_glsl_ctx_t *c) {
    if (c->tok == FT_SUB) { fsc_lex_next(c); fsc_val_t v = _parse_unary(c), r = v; for (int i = 0; i < v.type; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_fneg(r.r[i], v.r[i])); } return r; }
    if (c->tok == FT_ADD) { fsc_lex_next(c); return _parse_unary(c); }
    return _parse_postfix(c);
}
static fsc_val_t _mat_mul_vec(fsc_glsl_ctx_t *c, fsc_val_t m, fsc_val_t v) {
    int dim = (m.type == FSC_TY_MAT4) ? 4 : (m.type == FSC_TY_MAT3 ? 3 : 2);
    fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = (uint8_t)dim; uint32_t t = fsc_alloc_r(c);
    for (int row = 0; row < dim; row++) {
        uint32_t acc = fsc_alloc_r(c);
        if (m.is_mat == 2) {
            fsc_emit(c, fsc_fmul(acc, m.mat_r[row * dim], v.r[0]));
            for (int col = 1; col < dim; col++) fsc_emit(c, fsc_ffma(acc, m.mat_r[row * dim + col], v.r[col], acc));
        } else {
            uint32_t rb = m.cb_off + (uint32_t)row * 16U;
            fsc_emit(c, fsc_ldc32_bank(t, m.bank, rb)); fsc_emit(c, fsc_fmul(acc, t, v.r[0]));
            for (int col = 1; col < dim; col++) { fsc_emit(c, fsc_ldc32_bank(t, m.bank, rb + (uint32_t)col * 4U)); fsc_emit(c, fsc_ffma(acc, t, v.r[col], acc)); }
        }
        r.r[row] = (uint8_t)acc;
    }
    return r;
}
static fsc_val_t _binop(fsc_glsl_ctx_t *c, int op, fsc_val_t a, fsc_val_t b) {
    if (op == FT_MUL && a.is_mat) return _mat_mul_vec(c, a, b);
    uint8_t cnt = a.type > b.type ? a.type : b.type; fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = cnt;
    for (int i = 0; i < cnt; i++) {
        uint32_t ra = a.r[a.type == 1 ? 0 : i], rb = b.r[b.type == 1 ? 0 : i], rd = fsc_alloc_r(c);
        if (op == FT_ADD) fsc_emit(c, fsc_fadd(rd, ra, rb)); else if (op == FT_SUB) fsc_emit(c, fsc_fsub(rd, ra, rb));
        else if (op == FT_MUL) fsc_emit(c, fsc_fmul(rd, ra, rb));
        else if (op == FT_DIV) { uint32_t inv = fsc_alloc_r(c); fsc_emit(c, fsc_mufu(inv, rb, 4)); fsc_emit(c, fsc_fmul(rd, ra, inv)); }
        else if (op == FT_MOD) { uint32_t inv = fsc_alloc_r(c), q = fsc_alloc_r(c); fsc_emit(c, fsc_mufu(inv, rb, 4)); fsc_emit(c, fsc_fmul(q, ra, inv)); fsc_emit(c, fsc_floor(q, q)); fsc_emit(c, fsc_fmul(q, q, rb)); fsc_emit(c, fsc_fsub(rd, ra, q)); }
        else { uint32_t ia = fsc_alloc_r(c), ib = fsc_alloc_r(c), ir = fsc_alloc_r(c); fsc_emit(c, fsc_f2i_s32(ia, ra)); fsc_emit(c, fsc_f2i_s32(ib, rb)); fsc_emit(c, fsc_lop(ir, ia, ib, op == FT_BAND ? 0U : (op == FT_BOR ? 1U : 2U))); fsc_emit(c, fsc_i2f_s32(rd, ir)); }
        r.r[i] = (uint8_t)rd;
    }
    return r;
}
static fsc_val_t _parse_mul(fsc_glsl_ctx_t *c) { fsc_val_t v = _parse_unary(c); while ((c->tok == FT_MUL || c->tok == FT_DIV || c->tok == FT_MOD) && !c->err) { int op = c->tok; fsc_lex_next(c); v = _binop(c, op, v, _parse_unary(c)); } return v; }
static fsc_val_t _parse_add(fsc_glsl_ctx_t *c) { fsc_val_t v = _parse_mul(c); while ((c->tok == FT_ADD || c->tok == FT_SUB) && !c->err) { int op = c->tok; fsc_lex_next(c); v = _binop(c, op, v, _parse_mul(c)); } return v; }
static fsc_val_t _parse_bit(fsc_glsl_ctx_t *c) { fsc_val_t v = _parse_add(c); while ((c->tok == FT_BAND || c->tok == FT_BOR || c->tok == FT_BXOR) && !c->err) { int op = c->tok; fsc_lex_next(c); v = _binop(c, op, v, _parse_add(c)); } return v; }
fsc_val_t fsc_parse_cond_expr(fsc_glsl_ctx_t *c) {
    fsc_val_t a = _parse_bit(c);
    int cmp = (c->tok == FT_LT) ? 1 : (c->tok == FT_EQEQ ? 2 : (c->tok == FT_LE ? 3 : (c->tok == FT_GT ? 4 : (c->tok == FT_NEQ ? 5 : (c->tok == FT_GE ? 6 : 0)))));
    if (!cmp) return a;
    fsc_lex_next(c); fsc_val_t b = _parse_bit(c); fsc_emit(c, fsc_fsetp((uint32_t)cmp, 0, a.r[0], b.r[0]));
    if (c->tok == FT_QMARK) {
        fsc_lex_next(c); fsc_val_t vt = fsc_parse_expr(c); if (c->tok == FT_COLON) fsc_lex_next(c); else c->err = -25;
        fsc_val_t vf = fsc_parse_expr(c); uint8_t cnt = vt.type > vf.type ? vt.type : vf.type;
        fsc_val_t r; memset(&r, 0, sizeof(r)); r.type = cnt;
        for (int i = 0; i < cnt; i++) { r.r[i] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_selp(r.r[i], vt.r[vt.type == 1 ? 0 : i], vf.r[vf.type == 1 ? 0 : i], 0)); }
        return r;
    }
    return a;
}
fsc_val_t fsc_parse_expr(fsc_glsl_ctx_t *c) { return fsc_parse_cond_expr(c); }

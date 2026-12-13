/* fermi_glsl_stmt.c - GLSL Statements, CFG Dispatch, MRT Outputs & Entry Point */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int _swiz_c(char ch) {
    if (ch == 'x' || ch == 'r' || ch == 's') return 0; else if (ch == 'y' || ch == 'g' || ch == 't') return 1;
    if (ch == 'z' || ch == 'b' || ch == 'p') return 2; else if (ch == 'w' || ch == 'a' || ch == 'q') return 3;
    return -1;
}
static void _assign_regs(fsc_glsl_ctx_t *c, uint8_t dst[4], int dcnt, const char *mask, int op, fsc_val_t rhs) {
    int n = mask[0] ? (int)strlen(mask) : dcnt;
    for (int i = 0; i < n; i++) {
        int di = mask[0] ? _swiz_c(mask[i]) : i; if (di < 0 || di >= dcnt) continue;
        uint32_t rs = rhs.r[rhs.type == 1 ? 0 : (i < rhs.type ? i : 0)], rd = dst[di];
        if (op == FT_EQ) fsc_emit(c, fsc_mov(rd, rs)); else if (op == FT_ADDEQ) fsc_emit(c, fsc_fadd(rd, rd, rs));
        else if (op == FT_SUBEQ) fsc_emit(c, fsc_fsub(rd, rd, rs)); else if (op == FT_MULEQ) fsc_emit(c, fsc_fmul(rd, rd, rs));
        else if (op == FT_DIVEQ) { uint32_t t = fsc_alloc_r(c); fsc_emit(c, fsc_mufu(t, rs, 4)); fsc_emit(c, fsc_fmul(rd, rd, t)); }
    }
}

void fsc_parse_stmt(fsc_glsl_ctx_t *c) {
    if (c->tok == FT_SEMI) { fsc_lex_next(c); return; }
    if (c->tok == FT_LBRC) {
        fsc_lex_next(c);
        uint32_t sv = c->n_vars, sr = c->next_r;
        while (c->tok != FT_RBRC && c->tok != FT_EOF && !c->err) fsc_parse_stmt(c);
        c->n_vars = sv; c->next_r = sr;
        if (c->tok == FT_RBRC) fsc_lex_next(c);
        return;
    }
    if (fsc_parse_cfg_stmt(c)) return;
    if (c->tok == FT_ID && strcmp(c->id, "const") == 0) fsc_lex_next(c);
    if (c->tok == FT_ID) {
        int si = fsc_v5_find_struct(c, c->id);
        if (si >= 0) { fsc_v5_decl_struct_var(c, si); return; }
    }
    int ty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
    if ((ty >= 1 && ty <= 4) || ty == FSC_TY_MAT2) {
        int nreg = (ty == FSC_TY_MAT2) ? 4 : ty;
        fsc_lex_next(c);
        if (c->tok != FT_ID || c->n_vars >= FSC_MAX_VARS) { c->err = -30; return; }
        char vname[32]; snprintf(vname, sizeof(vname), "%.31s", c->id); fsc_lex_next(c);
        if (c->tok == FT_LBRK) {
            fsc_lex_next(c); int alen = (int)c->num; fsc_lex_next(c);
            if (c->tok == FT_RBRK) fsc_lex_next(c);
            for (int k = 0; k < alen && k < 16 && c->n_vars < FSC_MAX_VARS; k++) {
                fsc_var_t *av = &c->vars[c->n_vars++]; memset(av, 0, sizeof(*av));
                snprintf(av->name, sizeof(av->name), "%.24s$%d", vname, k);
                av->kind = FSC_VK_LOCAL; av->type = (uint8_t)ty;
                for (int i = 0; i < nreg; i++) av->regs[i] = (uint8_t)fsc_alloc_r(c);
            }
            if (c->tok == FT_SEMI) fsc_lex_next(c);
            return;
        }
        fsc_var_t *v = &c->vars[c->n_vars++]; memset(v, 0, sizeof(*v));
        snprintf(v->name, sizeof(v->name), "%.31s", vname);
        v->kind = FSC_VK_LOCAL; v->type = (uint8_t)ty;
        for (int i = 0; i < nreg; i++) v->regs[i] = (uint8_t)fsc_alloc_r(c);
        uint32_t save_r = c->next_r;
        if (c->tok == FT_EQ) {
            fsc_lex_next(c); fsc_val_t rv = fsc_parse_expr(c);
            if (ty == FSC_TY_MAT2) { for (int i = 0; i < 4; i++) fsc_emit(c, fsc_mov(v->regs[i], rv.mat_r[i])); }
            else _assign_regs(c, v->regs, ty, "", FT_EQ, rv);
        }
        c->next_r = save_r; if (c->tok == FT_SEMI) fsc_lex_next(c); return;
    }
    if (c->tok == FT_ID) {
        char name[64], mask[8] = { 0 }; int arr_idx = -1;
        memcpy(name, c->id, sizeof(name)); fsc_lex_next(c);
        if (c->tok == FT_LPAR) {
            fsc_lex_next(c); fsc_val_t args[6], dummy; char an[6][32]; int na = 0; memset(an, 0, sizeof(an));
            if (c->tok != FT_RPAR) while (na < 6 && !c->err) { if (c->tok == FT_ID) snprintf(an[na], 32, "%.31s", c->id); args[na++] = fsc_parse_expr(c); if (c->tok == FT_COMMA) fsc_lex_next(c); else break; }
            if (c->tok == FT_RPAR) fsc_lex_next(c);
            fsc_v5_call_fn(c, name, args, an, na, &dummy);
            if (c->tok == FT_SEMI) fsc_lex_next(c);
            return;
        }
        if (c->tok == FT_LBRK) {
            fsc_lex_next(c); if (c->tok == FT_NUM) { arr_idx = (int)c->num; fsc_lex_next(c); }
            if (c->tok == FT_RBRK) fsc_lex_next(c);
        }
        if (c->tok == FT_DOT) {
            fsc_lex_next(c);
            if (c->tok == FT_ID) {
                char sf[32]; snprintf(sf, sizeof(sf), "%.14s$%.14s", name, c->id);
                if (fsc_find_var(c, sf)) { snprintf(name, sizeof(name), "%s", sf); fsc_lex_next(c); if (c->tok == FT_DOT) { fsc_lex_next(c); snprintf(mask, sizeof(mask), "%.4s", c->id); fsc_lex_next(c); } }
                else { snprintf(mask, sizeof(mask), "%.4s", c->id); fsc_lex_next(c); }
            }
        }
        if (c->tok == FT_INC || c->tok == FT_DEC) {
            int inc = (c->tok == FT_INC); fsc_lex_next(c);
            fsc_var_t *v = fsc_find_var(c, name); if (!v) { c->err = -32; return; }
            uint32_t save_r = c->next_r, one = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(one, fsc_f2u(1.0f)));
            fsc_emit(c, inc ? fsc_fadd(v->regs[0], v->regs[0], one) : fsc_fsub(v->regs[0], v->regs[0], one));
            c->next_r = save_r; if (c->tok == FT_SEMI) fsc_lex_next(c); return;
        }
        int op = c->tok;
        if (op != FT_EQ && op != FT_ADDEQ && op != FT_SUBEQ && op != FT_MULEQ && op != FT_DIVEQ) { c->err = -31; return; }
        fsc_lex_next(c); uint32_t save_r = c->next_r; fsc_val_t rhs = fsc_parse_expr(c);
        if (strcmp(name, "gl_Position") == 0) { c->has_pos = 1; _assign_regs(c, c->pos_r, 4, mask, op, rhs); }
        else if (strcmp(name, "gl_FragColor") == 0) { c->has_col = 1; c->out->mrt_mask |= 1U; _assign_regs(c, c->mrt_r[0], 4, mask, op, rhs); }
        else if (strcmp(name, "gl_FragData") == 0 && arr_idx >= 0 && arr_idx < 4) { c->has_col = 1; c->out->mrt_mask |= (1U << (uint32_t)arr_idx); _assign_regs(c, c->mrt_r[arr_idx], 4, mask, op, rhs); }
        else {
            char lookup[64];
            if (arr_idx >= 0) snprintf(lookup, sizeof(lookup), "%.24s$%d", name, arr_idx); else snprintf(lookup, sizeof(lookup), "%s", name);
            fsc_var_t *v = fsc_find_var(c, lookup); if (!v) { c->err = -32; return; }
            _assign_regs(c, v->regs, v->type, mask, op, rhs);
        }
        c->next_r = save_r; if (c->tok == FT_SEMI) fsc_lex_next(c); return;
    }
    c->err = -33;
}

static void _emit_prologue(fsc_glsl_ctx_t *c) {
    if (c->stage == FSC_STAGE_VP) {
        for (int i = 0; i < 4; i++) c->pos_r[i] = (uint8_t)fsc_alloc_r(c);
        for (uint32_t i = 0; i < c->n_vars; i++) {
            fsc_var_t *v = &c->vars[i];
            if (v->kind == FSC_VK_ATTR) {
                uint32_t base = 0x080U + (uint32_t)v->slot * 16U;
                for (int k = 0; k < v->type; k++) { v->regs[k] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ald32(v->regs[k], base + (uint32_t)k * 4U)); }
            } else if (v->kind == FSC_VK_VARY) {
                for (int k = 0; k < v->type; k++) v->regs[k] = (uint8_t)fsc_alloc_r(c);
            }
        }
    } else {
        /* Reserve R0..R3 for RT0 (or R0..R15 when MRT RT1..RT3 are declared!) */
        int n_rt = (c->out->mrt_mask > 1U) ? 4 : 1;
        for (int rt = 0; rt < n_rt; rt++)
            for (int i = 0; i < 4; i++) c->mrt_r[rt][i] = (uint8_t)fsc_alloc_r(c);
        for (int i = 0; i < 4; i++) c->col_r[i] = c->mrt_r[0][i];
        for (uint32_t i = 0; i < c->n_vars; i++)
            if (c->vars[i].kind == FSC_VK_OUT && c->vars[i].slot < 4U)
                memcpy(c->vars[i].regs, c->mrt_r[c->vars[i].slot], 4);
        c->w_reg = fsc_alloc_r(c);
        fsc_emit(c, fsc_ipa_pass(c->w_reg, 0x07CU));
        fsc_emit(c, fsc_mufu(c->w_reg, c->w_reg, 4));
        for (uint32_t i = 0; i < c->n_vars; i++) {
            fsc_var_t *v = &c->vars[i];
            if (v->kind == FSC_VK_VARY) {
                uint32_t base = 0x080U + (uint32_t)v->slot * 16U;
                for (int k = 0; k < v->type; k++) { v->regs[k] = (uint8_t)fsc_alloc_r(c); fsc_emit(c, fsc_ipa_mul(v->regs[k], base + (uint32_t)k * 4U, c->w_reg)); }
            }
        }
    }
}

void fsc_emit_epilogue(fsc_glsl_ctx_t *c) {
    if (c->stage == FSC_STAGE_VP) {
        for (int k = 0; k < 4; k++) fsc_emit(c, fsc_ast32(0x070U + (uint32_t)k * 4U, c->pos_r[k]));
        for (uint32_t i = 0; i < c->n_vars; i++) {
            fsc_var_t *v = &c->vars[i];
            if (v->kind == FSC_VK_VARY) {
                uint32_t base = 0x080U + (uint32_t)v->slot * 16U;
                for (int k = 0; k < v->type; k++) fsc_emit(c, fsc_ast32(base + (uint32_t)k * 4U, v->regs[k]));
            }
        }
    }
    fsc_emit(c, fsc_exit());
}

int fsc_compile_glsl(const char *src, uint32_t stage, const fsc_prog_t *vp_ref, fsc_prog_t *out) {
    if (!src || !out) return -1;
    if (stage == FSC_STAGE_COMP || stage == FSC_STAGE_GP || stage == FSC_STAGE_TCS || stage == FSC_STAGE_TES)
        return fsc_v5_compile_compute(src, stage, out);
    if (stage != FSC_STAGE_VP && stage != FSC_STAGE_FP) return -1;
    memset(out, 0, sizeof(*out)); out->stage = stage;
    fsc_glsl_ctx_t *c = (fsc_glsl_ctx_t *)calloc(1, sizeof(*c));
    if (!c) return -1;
    c->p = src; c->stage = stage; c->out = out; c->vp_ref = vp_ref;
    fsc_lex_next(c);
    if (fsc_parse_globals(c) != 0 || c->err) { free(c); return -2; }
    while (c->tok != FT_LBRC && c->tok != FT_EOF) fsc_lex_next(c);
    if (c->tok != FT_LBRC) { free(c); return -3; }
    if (strstr(src, "gl_FragData")) out->mrt_mask |= 0xFU; /* reserve R0..R15 for gl_FragData[0..3] */
    _emit_prologue(c);
    fsc_parse_stmt(c);
    fsc_emit_epilogue(c);
    if (c->err) { int e = c->err; free(c); return e; }

    uint32_t sph[20], max_attr = out->n_attrs > 0 ? out->n_attrs : 1U, max_vary = out->n_varys;
    for (uint32_t i = 0; i < out->n_attrs; i++) if ((uint32_t)out->attrs[i].slot + 1U > max_attr) max_attr = (uint32_t)out->attrs[i].slot + 1U;
    for (uint32_t i = 0; i < out->n_varys; i++) if ((uint32_t)out->varys[i].slot + 1U > max_vary) max_vary = (uint32_t)out->varys[i].slot + 1U;
    if (stage == FSC_STAGE_VP) fsc_write_sph_vp(sph, max_attr, max_vary);
    else { fsc_write_sph_fp_mrt(sph, max_vary, out->mrt_mask ? out->mrt_mask : 1U); if (out->uses_fragcoord) sph[5] |= 0xF0000000U; if (out->uses_discard) sph[0] |= 0x00008000U; }
    memcpy(out->bin, sph, 80); memcpy(out->bin + 80, c->insns, c->n_insns * 8U);
    out->bytes = 80U + c->n_insns * 8U; out->gpr = c->max_r < 20U ? 20U : ((c->max_r + 3U) & ~3U);
    if (out->gpr > 63U) out->gpr = 63U;
    free(c); return 0;
}

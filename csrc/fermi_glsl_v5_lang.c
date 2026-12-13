/* fermi_glsl_v5_lang.c - GLSL 4.50 Structs, User Functions, do-while & switch/case */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <stdio.h>
#include <string.h>

int fsc_v5_find_struct(fsc_glsl_ctx_t *c, const char *name) {
    for (uint32_t i = 0; i < c->n_structs; i++) if (strcmp(c->structs[i].name, name) == 0) return (int)i;
    return -1;
}

int fsc_v5_parse_struct(fsc_glsl_ctx_t *c) {
    fsc_lex_next(c); if (c->tok != FT_ID || c->n_structs >= 8) { c->err = -50; return -1; }
    fsc_struct_t *st = &c->structs[c->n_structs++]; memset(st, 0, sizeof(*st));
    snprintf(st->name, sizeof(st->name), "%.31s", c->id); fsc_lex_next(c);
    if (c->tok != FT_LBRC) { c->err = -50; return -1; }
    fsc_lex_next(c);
    while (c->tok != FT_RBRC && c->tok != FT_EOF && !c->err) {
        int ty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0; if (!ty) { fsc_lex_next(c); continue; }
        fsc_lex_next(c);
        if (c->tok == FT_ID && st->n_fields < 8) { snprintf(st->f_name[st->n_fields], 24, "%.23s", c->id); st->f_type[st->n_fields++] = (uint8_t)ty; fsc_lex_next(c); }
        if (c->tok == FT_SEMI) fsc_lex_next(c);
    }
    if (c->tok == FT_RBRC) { fsc_lex_next(c); } if (c->tok == FT_SEMI) { fsc_lex_next(c); }
    return 0;
}

int fsc_v5_decl_struct_var(fsc_glsl_ctx_t *c, int si) {
    fsc_struct_t *st = &c->structs[si]; fsc_lex_next(c);
    if (c->tok != FT_ID) { c->err = -51; return -1; }
    char vname[32]; snprintf(vname, sizeof(vname), "%.31s", c->id); fsc_lex_next(c);
    fsc_var_t *fv[8] = { NULL };
    for (uint8_t f = 0; f < st->n_fields; f++) {
        if (c->n_vars >= FSC_MAX_VARS) { c->err = -51; return -1; }
        fsc_var_t *v = &c->vars[c->n_vars++]; memset(v, 0, sizeof(*v));
        snprintf(v->name, sizeof(v->name), "%.14s$%.14s", vname, st->f_name[f]);
        v->kind = FSC_VK_LOCAL; v->type = st->f_type[f];
        for (int k = 0; k < v->type; k++) v->regs[k] = (uint8_t)fsc_alloc_r(c);
        fv[f] = v;
    }
    if (c->tok == FT_EQ) {
        fsc_lex_next(c);
        if (c->tok == FT_ID && strcmp(c->id, st->name) == 0) {
            fsc_lex_next(c); if (c->tok == FT_LPAR) fsc_lex_next(c);
            for (uint8_t f = 0; f < st->n_fields && c->tok != FT_RPAR; f++) {
                uint32_t sr = c->next_r; fsc_val_t val = fsc_parse_expr(c);
                for (int k = 0; k < fv[f]->type; k++) fsc_emit(c, fsc_mov(fv[f]->regs[k], val.r[val.type == 1 ? 0 : k]));
                c->next_r = sr; if (c->tok == FT_COMMA) fsc_lex_next(c);
            }
            if (c->tok == FT_RPAR) fsc_lex_next(c);
        }
    }
    if (c->tok == FT_SEMI) fsc_lex_next(c);
    return 0;
}

int fsc_v5_parse_fn_def(fsc_glsl_ctx_t *c, int ret_ty, const char *name) {
    if (c->n_fns >= 12) { c->err = -52; return -1; }
    fsc_fn_t *fn = &c->fns[c->n_fns++]; memset(fn, 0, sizeof(*fn));
    snprintf(fn->name, sizeof(fn->name), "%.31s", name);
    fn->ret_type = (uint8_t)ret_ty;
    fsc_lex_next(c); /* consume '(' */
    while (c->tok != FT_RPAR && c->tok != FT_EOF && !c->err) {
        uint8_t q = 0;
        if (c->tok == FT_ID && strcmp(c->id, "in") == 0) fsc_lex_next(c);
        else if (c->tok == FT_ID && strcmp(c->id, "out") == 0) { q = 1; fsc_lex_next(c); }
        else if (c->tok == FT_ID && strcmp(c->id, "inout") == 0) { q = 2; fsc_lex_next(c); }
        int pty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
        if (pty && fn->n_params < 6) {
            fsc_lex_next(c);
            if (c->tok == FT_ID) {
                snprintf(fn->p_name[fn->n_params], sizeof(fn->p_name[0]), "%.23s", c->id);
                fn->p_type[fn->n_params] = (uint8_t)pty;
                fn->p_qual[fn->n_params++] = q;
                fsc_lex_next(c);
            }
        } else fsc_lex_next(c);
        if (c->tok == FT_COMMA) fsc_lex_next(c);
    }
    if (c->tok == FT_RPAR) fsc_lex_next(c);
    if (c->tok != FT_LBRC) { c->err = -52; return -1; }
    fn->body_p = c->p - 1; /* points directly at '{' */
    int depth = 1; fsc_lex_next(c);
    while (depth > 0 && c->tok != FT_EOF) {
        if (c->tok == FT_LBRC) depth++; else if (c->tok == FT_RBRC) depth--;
        fsc_lex_next(c);
    }
    return 0;
}

int fsc_v5_call_fn(fsc_glsl_ctx_t *c, const char *name, fsc_val_t args[6],
                   char arg_names[6][32], int na, fsc_val_t *res) {
    fsc_fn_t *fn = NULL;
    for (uint32_t i = 0; i < c->n_fns; i++)
        if (strcmp(c->fns[i].name, name) == 0) { fn = &c->fns[i]; break; }
    if (!fn) return 0;

    const char *sp = c->p; int stok = c->tok; char sid[64]; memcpy(sid, c->id, sizeof(sid)); float snum = c->num;
    uint32_t sv = c->n_vars;
    int prev_in_fn = c->in_fn, prev_nret = c->n_fn_ret;
    fsc_val_t prev_ret = c->fn_ret;
    size_t prev_patches[8]; memcpy(prev_patches, c->fn_ret_patches, sizeof(prev_patches));

    memset(&c->fn_ret, 0, sizeof(c->fn_ret));
    c->fn_ret.type = fn->ret_type;
    for (int k = 0; k < fn->ret_type; k++) c->fn_ret.r[k] = (uint8_t)fsc_alloc_r(c);
    c->in_fn = 1; c->n_fn_ret = 0;

    fsc_var_t *pvars[6] = { NULL };
    for (int i = 0; i < fn->n_params && i < na; i++) {
        if (c->n_vars >= FSC_MAX_VARS) { c->err = -53; break; }
        fsc_var_t *v = &c->vars[c->n_vars++]; memset(v, 0, sizeof(*v));
        snprintf(v->name, sizeof(v->name), "%.31s", fn->p_name[i]);
        v->kind = FSC_VK_LOCAL; v->type = fn->p_type[i];
        for (int k = 0; k < v->type; k++) {
            v->regs[k] = (uint8_t)fsc_alloc_r(c);
            if (fn->p_qual[i] != 1) fsc_emit(c, fsc_mov(v->regs[k], args[i].r[args[i].type == 1 ? 0 : k]));
        }
        pvars[i] = v;
    }

    size_t ssy_idx = c->n_insns;
    fsc_emit(c, fsc_ssy(0));
    c->p = fn->body_p; fsc_lex_next(c);
    fsc_parse_stmt(c);
    size_t end_idx = c->n_insns;
    fsc_emit(c, fsc_nop_s());
    for (int i = 0; i < c->n_fn_ret; i++) fsc_patch_rel(c->insns, c->fn_ret_patches[i], end_idx);
    fsc_patch_rel(c->insns, ssy_idx, end_idx + 1);

    /* Copy back out / inout parameters to caller variables */
    for (int i = 0; i < fn->n_params && i < na; i++)
        if (fn->p_qual[i] && pvars[i] && arg_names[i][0]) {
            fsc_var_t *cv = fsc_find_var(c, arg_names[i]);
            if (cv) for (int k = 0; k < cv->type; k++) fsc_emit(c, fsc_mov(cv->regs[k], pvars[i]->regs[k]));
        }
    *res = c->fn_ret; c->n_vars = sv; c->in_fn = prev_in_fn; c->n_fn_ret = prev_nret; c->fn_ret = prev_ret;
    memcpy(c->fn_ret_patches, prev_patches, sizeof(prev_patches));
    c->p = sp; c->tok = stok; memcpy(c->id, sid, sizeof(sid)); c->num = snum;
    return 1;
}

int fsc_v5_parse_do_switch(fsc_glsl_ctx_t *c) {
    if (strcmp(c->id, "do") == 0) {
        fsc_lex_next(c);
        if (c->n_loops >= 8) { c->err = -54; return 1; }
        size_t pbk_idx = c->n_insns; fsc_emit(c, fsc_pbk(0)); size_t head_idx = c->n_insns;
        fsc_loop_t *lp = &c->loops[c->n_loops++]; lp->n_cont = 0; fsc_parse_stmt(c);
        size_t cond_idx = c->n_insns;
        for (int i = 0; i < lp->n_cont; i++) fsc_patch_rel(c->insns, lp->cont_patches[i], cond_idx);
        c->n_loops--;
        if (c->tok == FT_ID && strcmp(c->id, "while") == 0) fsc_lex_next(c);
        if (c->tok == FT_LPAR) fsc_lex_next(c);
        uint32_t sr = c->next_r; (void)fsc_parse_expr(c); c->next_r = sr;
        if (c->tok == FT_RPAR) { fsc_lex_next(c); } if (c->tok == FT_SEMI) { fsc_lex_next(c); }
        size_t br_idx = c->n_insns; fsc_emit(c, fsc_bra_p(0, 0, 0)); fsc_patch_rel(c->insns, br_idx, head_idx);
        size_t end_idx = c->n_insns; fsc_emit(c, fsc_nop()); fsc_patch_rel(c->insns, pbk_idx, end_idx);
        return 1;
    }
    if (strcmp(c->id, "switch") == 0) {
        fsc_lex_next(c);
        if (c->tok == FT_LPAR) fsc_lex_next(c);
        uint32_t sr = c->next_r;
        fsc_val_t sv = fsc_parse_expr(c);
        uint32_t key = fsc_alloc_r(c); fsc_emit(c, fsc_mov(key, sv.r[0]));
        if (c->tok == FT_RPAR) fsc_lex_next(c);
        if (c->tok != FT_LBRC) { c->err = -55; return 1; }
        fsc_lex_next(c);
        size_t pbk_idx = c->n_insns; fsc_emit(c, fsc_pbk(0));
        while (c->tok != FT_RBRC && c->tok != FT_EOF && !c->err) {
            if (c->tok == FT_ID && (strcmp(c->id, "case") == 0 || strcmp(c->id, "default") == 0)) {
                int is_def = (c->id[0] == 'd'); fsc_lex_next(c);
                size_t ssy = 0, brf = 0;
                if (!is_def) {
                    float cv = c->num; fsc_lex_next(c);
                    uint32_t cr = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(cr, fsc_f2u(cv)));
                    fsc_emit(c, fsc_fsetp(2U, 0, key, cr));
                    ssy = c->n_insns; fsc_emit(c, fsc_ssy(0));
                    brf = c->n_insns; fsc_emit(c, fsc_bra_p(0, 1, 0));
                }
                if (c->tok == FT_COLON) fsc_lex_next(c);
                while (c->tok != FT_RBRC && c->tok != FT_EOF &&
                       !(c->tok == FT_ID && (strcmp(c->id, "case") == 0 || strcmp(c->id, "default") == 0)))
                    fsc_parse_stmt(c);
                if (!is_def) {
                    size_t ce = c->n_insns; fsc_emit(c, fsc_nop_s());
                    fsc_patch_rel(c->insns, brf, ce); fsc_patch_rel(c->insns, ssy, ce + 1);
                }
            } else fsc_lex_next(c);
        }
        if (c->tok == FT_RBRC) fsc_lex_next(c);
        size_t end_idx = c->n_insns; fsc_emit(c, fsc_nop());
        fsc_patch_rel(c->insns, pbk_idx, end_idx);
        c->next_r = sr;
        return 1;
    }
    return 0;
}

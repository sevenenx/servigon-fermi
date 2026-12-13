/* fermi_glsl_v5_stages.c - GLSL Compute, Geometry & Tessellation -> Real sm_21 SASS */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Compiles GL_COMPUTE_SHADER / GS / TCS-TES expansion kernels directly into executable
 * 0x90C0 sm_21 SASS! CB0 layout: [0..56]=SSBO0..7 64-bit GPU VAs, [64]=count_u32, [68..]=uniforms */
static void _emit_ssbo_addr(fsc_glsl_ctx_t *c, uint32_t bind, uint32_t idx_f, uint32_t stride_shl) {
    uint32_t ii = fsc_alloc_r(c), lo = fsc_alloc_r(c), hi = fsc_alloc_r(c);
    fsc_emit(c, fsc_f2i_s32(ii, idx_f));
    fsc_emit(c, fsc_shl(lo, ii, stride_shl));
    fsc_emit(c, fsc_shr(hi, ii, 32U - stride_shl));
    fsc_emit(c, fsc_ldc64(4, bind * 8U));
    fsc_emit(c, fsc_iadd_cc(4, 4, lo));
    fsc_emit(c, fsc_iadd_x(5, 5, hi));
}

static int _parse_comp_globals(fsc_glsl_ctx_t *c) {
    fsc_prog_t *o = c->out;
    o->local_x = 64; o->local_y = 1; o->local_z = 1; o->cb0_bytes = 68;
    while (c->tok != FT_EOF && !c->err) {
        int bind = -1;
        if (c->tok == FT_ID && strcmp(c->id, "layout") == 0) {
            fsc_lex_next(c); if (c->tok == FT_LPAR) fsc_lex_next(c);
            while (c->tok != FT_RPAR && c->tok != FT_EOF) {
                if (c->tok == FT_ID) {
                    char k[32]; snprintf(k, sizeof(k), "%.31s", c->id); fsc_lex_next(c);
                    if (c->tok == FT_EQ) {
                        fsc_lex_next(c); uint32_t v = (uint32_t)c->num; fsc_lex_next(c);
                        if (strcmp(k, "local_size_x") == 0) o->local_x = v;
                        else if (strcmp(k, "local_size_y") == 0) o->local_y = v;
                        else if (strcmp(k, "local_size_z") == 0) o->local_z = v;
                        else if (strcmp(k, "binding") == 0) bind = (int)v;
                        else if (strcmp(k, "max_vertices") == 0 || strcmp(k, "vertices") == 0) o->gs_max_verts = v;
                        continue;
                    }
                } else fsc_lex_next(c);
            }
            if (c->tok == FT_RPAR) fsc_lex_next(c);
        }
        if (c->tok == FT_ID && strcmp(c->id, "struct") == 0) { fsc_v5_parse_struct(c); continue; }
        if (c->tok == FT_ID && strcmp(c->id, "buffer") == 0) {
            fsc_lex_next(c); if (c->tok == FT_ID) fsc_lex_next(c);
            if (c->tok == FT_LBRC) fsc_lex_next(c);
            int ty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : FSC_TY_FLOAT;
            fsc_lex_next(c);
            if (c->tok == FT_ID && o->n_ssbos < 8) {
                fsc_var_t v; memset(&v, 0, sizeof(v));
                snprintf(v.name, sizeof(v.name), "%.31s", c->id);
                v.kind = FSC_VK_SSBO; v.type = (uint8_t)ty;
                v.slot = (uint16_t)(bind >= 0 ? bind : (int)o->n_ssbos);
                o->ssbos[o->n_ssbos++] = v;
                if (c->n_vars < FSC_MAX_VARS) c->vars[c->n_vars++] = v;
            }
            while (c->tok != FT_RBRC && c->tok != FT_EOF) fsc_lex_next(c);
            if (c->tok == FT_RBRC) fsc_lex_next(c);
            if (c->tok == FT_ID) fsc_lex_next(c);
            if (c->tok == FT_SEMI) fsc_lex_next(c);
            continue;
        }
        if (c->tok == FT_ID && strcmp(c->id, "shared") == 0) {
            fsc_lex_next(c); fsc_lex_next(c); /* type + name */
            if (c->tok == FT_LBRK) { fsc_lex_next(c); o->shared_bytes += (uint32_t)c->num * 4U; }
            while (c->tok != FT_SEMI && c->tok != FT_EOF) fsc_lex_next(c);
            if (c->tok == FT_SEMI) fsc_lex_next(c);
            continue;
        }
        if (c->tok == FT_ID && strcmp(c->id, "uniform") == 0) {
            fsc_lex_next(c); int ty = fsc_parse_type(c->id); fsc_lex_next(c);
            if (ty && c->tok == FT_ID && o->n_unifs < 32) {
                fsc_var_t v; memset(&v, 0, sizeof(v));
                snprintf(v.name, sizeof(v.name), "%.31s", c->id);
                v.kind = FSC_VK_UNIF; v.type = (uint8_t)ty; v.bank = 0;
                uint32_t nfl = (ty == FSC_TY_MAT4) ? 16U : (uint32_t)ty;
                uint32_t al = (nfl >= 4U) ? 16U : 4U;
                uint32_t off = (o->cb0_bytes + al - 1U) & ~(al - 1U);
                v.slot = (uint16_t)off; o->cb0_bytes = off + nfl * 4U;
                o->unifs[o->n_unifs++] = v;
                if (c->n_vars < FSC_MAX_VARS) c->vars[c->n_vars++] = v;
            }
            while (c->tok != FT_SEMI && c->tok != FT_EOF) fsc_lex_next(c);
            if (c->tok == FT_SEMI) fsc_lex_next(c);
            continue;
        }
        if (c->tok == FT_ID && strcmp(c->id, "void") == 0) {
            fsc_lex_next(c);
            if (c->tok == FT_ID && strcmp(c->id, "main") == 0) return 0;
            char fnm[64]; memcpy(fnm, c->id, sizeof(fnm)); fsc_lex_next(c);
            if (c->tok == FT_LPAR) { fsc_v5_parse_fn_def(c, 0, fnm); continue; }
        }
        int rty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
        if (rty) {
            fsc_lex_next(c);
            if (c->tok == FT_ID) {
                char fnm[64]; memcpy(fnm, c->id, sizeof(fnm)); fsc_lex_next(c);
                if (c->tok == FT_LPAR) { fsc_v5_parse_fn_def(c, rty, fnm); continue; }
            }
        }
        fsc_lex_next(c);
    }
    return 0;
}

static void _comp_parse_ssbo_write(fsc_glsl_ctx_t *c, fsc_var_t *v) {
    fsc_lex_next(c); /* consume '[' */
    uint32_t sr = c->next_r;
    fsc_val_t idx = fsc_parse_expr(c);
    if (c->tok == FT_RBRK) fsc_lex_next(c);
    int comp = -1;
    if (c->tok == FT_DOT) {
        fsc_lex_next(c);
        if (c->id[0] == 'x' || c->id[0] == 'r') comp = 0;
        else if (c->id[0] == 'y' || c->id[0] == 'g') comp = 1;
        else if (c->id[0] == 'z' || c->id[0] == 'b') comp = 2;
        else if (c->id[0] == 'w' || c->id[0] == 'a') comp = 3;
        fsc_lex_next(c);
    }
    if (c->tok == FT_EQ) fsc_lex_next(c);
    fsc_val_t rhs = fsc_parse_expr(c);
    uint32_t sh = (v->type == 4) ? 4U : (v->type == 2 ? 3U : 2U);
    _emit_ssbo_addr(c, v->slot, idx.r[0], sh);
    if (comp >= 0) {
        if (comp > 0) {
            uint32_t bo = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(bo, (uint32_t)comp * 4U));
            fsc_emit(c, fsc_iadd_cc(4, 4, bo)); fsc_emit(c, fsc_iadd_x(5, 5, FSC_RZ));
        }
        fsc_emit(c, fsc_st32(4, rhs.r[0]));
    } else {
        for (int k = 0; k < v->type; k++) {
            if (k > 0) {
                uint32_t four = fsc_alloc_r(c); fsc_emit(c, fsc_mov32i(four, 4U));
                fsc_emit(c, fsc_iadd_cc(4, 4, four)); fsc_emit(c, fsc_iadd_x(5, 5, FSC_RZ));
            }
            fsc_emit(c, fsc_st32(4, rhs.r[rhs.type == 1 ? 0 : k]));
        }
    }
    c->next_r = sr;
    if (c->tok == FT_SEMI) fsc_lex_next(c);
}

int fsc_v5_compile_compute(const char *src, uint32_t stage, fsc_prog_t *out) {
    memset(out, 0, sizeof(*out)); out->stage = stage;
    fsc_glsl_ctx_t *c = (fsc_glsl_ctx_t *)calloc(1, sizeof(*c));
    if (!c) return -1;
    c->p = src; c->stage = stage; c->out = out;
    fsc_lex_next(c);
    if (_parse_comp_globals(c) != 0 || c->err) { free(c); return -2; }
    while (c->tok != FT_LBRC && c->tok != FT_EOF) fsc_lex_next(c);
    if (c->tok != FT_LBRC) { free(c); return -3; }

    /* Reserve R0..R9: R0=gid_u32, R1=count, R4:R5=ptr scratch, R6=gid_f32, R7=lid_f32, R8=wgid_f32 */
    c->next_r = 10; c->max_r = 10;
    fsc_emit(c, fsc_s2r(0, 0x25)); fsc_emit(c, fsc_s2r(1, 0x29)); fsc_emit(c, fsc_s2r(2, 0x21));
    fsc_emit(c, fsc_i2f_s32(7, 2)); fsc_emit(c, fsc_i2f_s32(8, 0));
    fsc_emit(c, fsc_imad(0, 0, 1, 2)); fsc_emit(c, fsc_i2f_s32(6, 0));
    fsc_emit(c, fsc_ldc32(1, 64)); fsc_emit(c, fsc_isetp(6, 0, 0, 1)); fsc_emit(c, fsc_exit_p(0));

    fsc_lex_next(c); /* enter main '{' */
    while (c->tok != FT_RBRC && c->tok != FT_EOF && !c->err) {
        if (c->tok == FT_ID && strcmp(c->id, "barrier") == 0) {
            fsc_lex_next(c); if (c->tok == FT_LPAR) { fsc_lex_next(c); }
            if (c->tok == FT_RPAR) { fsc_lex_next(c); } if (c->tok == FT_SEMI) { fsc_lex_next(c); }
            if (c->out->shared_bytes < 256U) c->out->shared_bytes = 256U;
            fsc_emit(c, fsc_bar_sync(0)); continue;
        }
        if (c->tok == FT_ID) {
            fsc_var_t *v = fsc_find_var(c, c->id);
            if (v && v->kind == FSC_VK_SSBO) {
                fsc_lex_next(c);
                if (c->tok == FT_LBRK) { _comp_parse_ssbo_write(c, v); continue; }
            }
        }
        fsc_parse_stmt(c);
    }
    fsc_emit(c, fsc_membar_sys()); fsc_emit(c, fsc_exit());
    if (c->err) { int e = c->err; free(c); return e; }
    memcpy(out->bin, c->insns, c->n_insns * 8U);
    out->bytes = c->n_insns * 8U;
    out->gpr = c->max_r < 24U ? 24U : ((c->max_r + 3U) & ~3U);
    if (out->gpr > 63U) out->gpr = 63U;
    free(c);
    return 0;
}

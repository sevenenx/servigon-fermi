/* fermi_glsl_lex.c - GLSL 1.00..4.50 Lexer, Structs, Arrays, UBOs, Fns & Globals */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const fsc_var_t *fsc_find_unif(const fsc_prog_t *p, const char *name) {
    for (uint32_t i = 0; i < p->n_unifs; i++)
        if (strcmp(p->unifs[i].name, name) == 0) return &p->unifs[i];
    return NULL;
}
const fsc_var_t *fsc_find_attr(const fsc_prog_t *p, const char *name) {
    for (uint32_t i = 0; i < p->n_attrs; i++)
        if (strcmp(p->attrs[i].name, name) == 0) return &p->attrs[i];
    return NULL;
}
void fsc_emit(fsc_glsl_ctx_t *c, uint64_t ins) {
    if (c->n_insns >= FSC_MAX_INSNS) { c->err = -1; return; }
    c->insns[c->n_insns++] = ins;
}
uint32_t fsc_alloc_r(fsc_glsl_ctx_t *c) {
    if (c->next_r >= 62U) { c->err = -2; return 61U; }
    uint32_t r = c->next_r++; if (c->next_r > c->max_r) c->max_r = c->next_r; return r;
}
uint32_t fsc_alloc_r_aligned(fsc_glsl_ctx_t *c, uint32_t align) {
    uint32_t r = (c->next_r + align - 1U) & ~(align - 1U);
    if (r + align > 62U) { c->err = -2; return 0; }
    c->next_r = r + align; if (c->next_r > c->max_r) c->max_r = c->next_r; return r;
}
fsc_var_t *fsc_find_var(fsc_glsl_ctx_t *c, const char *name) {
    for (int i = (int)c->n_vars - 1; i >= 0; i--)
        if (strcmp(c->vars[i].name, name) == 0) return &c->vars[i];
    return NULL;
}

int fsc_parse_type(const char *id) {
    if (strcmp(id, "float") == 0 || strcmp(id, "int") == 0 || strcmp(id, "uint") == 0 || strcmp(id, "bool") == 0) return FSC_TY_FLOAT;
    if (strcmp(id, "vec2") == 0 || strcmp(id, "ivec2") == 0 || strcmp(id, "uvec2") == 0) return FSC_TY_VEC2;
    if (strcmp(id, "vec3") == 0 || strcmp(id, "ivec3") == 0 || strcmp(id, "uvec3") == 0) return FSC_TY_VEC3;
    if (strcmp(id, "vec4") == 0 || strcmp(id, "ivec4") == 0 || strcmp(id, "uvec4") == 0) return FSC_TY_VEC4;
    if (strcmp(id, "mat2") == 0) return FSC_TY_MAT2;
    if (strcmp(id, "mat3") == 0) return FSC_TY_MAT3;
    if (strcmp(id, "mat4") == 0) return FSC_TY_MAT4;
    if (strcmp(id, "sampler2D") == 0 || strcmp(id, "sampler2DArray") == 0 || strcmp(id, "sampler3D") == 0) return FSC_TY_SAMP2D;
    if (strcmp(id, "samplerCube") == 0) return FSC_TY_SAMPCUBE;
    if (strcmp(id, "sampler2DShadow") == 0) return FSC_TY_SAMPSHADOW;
    return 0;
}

void fsc_lex_next(fsc_glsl_ctx_t *c) {
    const char *p = c->p;
    for (;;) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
        if (p[0] == '/' && p[1] == '*') { p += 2; while (*p && !(p[0] == '*' && p[1] == '/')) p++; if (*p) p += 2; continue; }
        if (p[0] == '#') { while (*p && *p != '\n') p++; continue; }
        break;
    }
    if (!*p) { c->p = p; c->tok = FT_EOF; c->id[0] = 0; return; }
    if (isalpha((unsigned char)*p) || *p == '_') {
        size_t n = 0;
        while ((isalnum((unsigned char)*p) || *p == '_') && n + 1 < sizeof(c->id)) c->id[n++] = *p++;
        c->id[n] = 0; c->p = p; c->tok = FT_ID; return;
    }
    if (isdigit((unsigned char)*p) || (p[0] == '.' && isdigit((unsigned char)p[1]))) {
        char *end = NULL; c->num = strtof(p, &end);
        if (*end == 'f' || *end == 'F' || *end == 'u' || *end == 'U') end++;
        c->p = end; c->tok = FT_NUM; return;
    }
    c->p = p + 1;
    switch (*p) {
        case '(': c->tok = FT_LPAR; return; case ')': c->tok = FT_RPAR; return;
        case '{': c->tok = FT_LBRC; return; case '}': c->tok = FT_RBRC; return;
        case '[': c->tok = FT_LBRK; return; case ']': c->tok = FT_RBRK; return;
        case ';': c->tok = FT_SEMI; return; case ',': c->tok = FT_COMMA; return;
        case '.': c->tok = FT_DOT;  return; case '?': c->tok = FT_QMARK; return;
        case ':': c->tok = FT_COLON; return; case '%': c->tok = FT_MOD; return;
        case '^': c->tok = FT_BXOR; return;
        case '&': if (p[1] == '&') { c->p++; c->tok = FT_ANDAND; } else c->tok = FT_BAND; return;
        case '|': if (p[1] == '|') { c->p++; c->tok = FT_OROR;   } else c->tok = FT_BOR;  return;
        case '+': if (p[1] == '=') { c->p++; c->tok = FT_ADDEQ; } else if (p[1] == '+') { c->p++; c->tok = FT_INC; } else c->tok = FT_ADD; return;
        case '-': if (p[1] == '=') { c->p++; c->tok = FT_SUBEQ; } else if (p[1] == '-') { c->p++; c->tok = FT_DEC; } else c->tok = FT_SUB; return;
        case '*': if (p[1] == '=') { c->p++; c->tok = FT_MULEQ; } else c->tok = FT_MUL; return;
        case '/': if (p[1] == '=') { c->p++; c->tok = FT_DIVEQ; } else c->tok = FT_DIV; return;
        case '=': if (p[1] == '=') { c->p++; c->tok = FT_EQEQ;  } else c->tok = FT_EQ;  return;
        case '!': if (p[1] == '=') { c->p++; c->tok = FT_NEQ;   } else c->tok = FT_BANG; return;
        case '<': if (p[1] == '=') { c->p++; c->tok = FT_LE; } else if (p[1] == '<') { c->p++; c->tok = FT_SHL; } else c->tok = FT_LT; return;
        case '>': if (p[1] == '=') { c->p++; c->tok = FT_GE; } else if (p[1] == '>') { c->p++; c->tok = FT_SHR; } else c->tok = FT_GT; return;
        default: c->err = -1; c->tok = FT_EOF; return;
    }
}

static void _skip_qual(fsc_glsl_ctx_t *c) {
    while (c->tok == FT_ID && (strcmp(c->id, "highp") == 0 || strcmp(c->id, "mediump") == 0 ||
           strcmp(c->id, "lowp") == 0 || strcmp(c->id, "const") == 0 || strcmp(c->id, "flat") == 0)) fsc_lex_next(c);
}
static uint32_t _ty_nfl(int ty) {
    return (ty == FSC_TY_MAT4) ? 16U : (ty == FSC_TY_MAT3 ? 12U : (ty == FSC_TY_MAT2 ? 8U : (uint32_t)ty));
}

static void _parse_layout(fsc_glsl_ctx_t *c, int *loc, int *bind) {
    fsc_lex_next(c); if (c->tok != FT_LPAR) return; fsc_lex_next(c);
    while (c->tok != FT_RPAR && c->tok != FT_EOF) {
        if (c->tok == FT_ID && (strcmp(c->id, "location") == 0 || strcmp(c->id, "binding") == 0)) {
            int is_b = (c->id[0] == 'b'); fsc_lex_next(c);
            if (c->tok == FT_EQ) { fsc_lex_next(c); if (c->tok == FT_NUM) { if (is_b) *bind = (int)c->num; else *loc = (int)c->num; } }
        }
        fsc_lex_next(c);
    }
    if (c->tok == FT_RPAR) fsc_lex_next(c);
}

static void _parse_ubo(fsc_glsl_ctx_t *c, uint8_t bank) {
    fsc_prog_t *o = c->out; uint32_t boff = 0; fsc_lex_next(c);
    while (c->tok != FT_RBRC && c->tok != FT_EOF && !c->err) {
        _skip_qual(c); int ty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
        if (!ty) { fsc_lex_next(c); continue; }
        fsc_lex_next(c); if (c->tok != FT_ID) break;
        fsc_var_t v; memset(&v, 0, sizeof(v)); snprintf(v.name, sizeof(v.name), "%.31s", c->id);
        v.kind = FSC_VK_UNIF; v.type = (uint8_t)ty; v.bank = bank; fsc_lex_next(c);
        uint32_t alen = 1U;
        if (c->tok == FT_LBRK) { fsc_lex_next(c); alen = (uint32_t)c->num; v.arr_len = (uint8_t)alen; fsc_lex_next(c); if (c->tok == FT_RBRK) fsc_lex_next(c); }
        uint32_t nfl = _ty_nfl(ty), al = (nfl >= 4U || alen > 1U) ? 16U : (nfl == 2U ? 8U : 4U);
        boff = (boff + al - 1U) & ~(al - 1U); v.slot = (uint16_t)boff;
        uint32_t estr = (alen > 1U && nfl < 4U) ? 16U : nfl * 4U;
        boff += alen * estr;
        if (o->n_unifs < 32) o->unifs[o->n_unifs++] = v;
        if (c->n_vars < FSC_MAX_VARS) c->vars[c->n_vars++] = v;
        if (c->tok == FT_SEMI) fsc_lex_next(c);
    }
    if (c->tok == FT_RBRC) { fsc_lex_next(c); } if (c->tok == FT_ID) { fsc_lex_next(c); } if (c->tok == FT_SEMI) { fsc_lex_next(c); }
}

int fsc_parse_globals(fsc_glsl_ctx_t *c) {
    fsc_prog_t *o = c->out; uint32_t n_samps = 0;
    while (c->tok != FT_EOF && !c->err) {
        int loc = -1, bind = -1;
        if (c->tok == FT_ID && strcmp(c->id, "layout") == 0) _parse_layout(c, &loc, &bind);
        if (c->tok == FT_ID && strcmp(c->id, "struct") == 0) { if (fsc_v5_parse_struct(c) != 0) return -1; continue; }
        if (c->tok == FT_ID && strcmp(c->id, "precision") == 0) { while (c->tok != FT_SEMI && c->tok != FT_EOF) fsc_lex_next(c); if (c->tok == FT_SEMI) fsc_lex_next(c); continue; }
        if (c->tok == FT_ID && strcmp(c->id, "void") == 0) {
            fsc_lex_next(c);
            if (c->tok == FT_ID && strcmp(c->id, "main") == 0) return 0;
            char fnm[64]; memcpy(fnm, c->id, sizeof(fnm)); fsc_lex_next(c);
            if (c->tok == FT_LPAR) { fsc_v5_parse_fn_def(c, 0, fnm); continue; }
            return 0;
        }
        int fty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
        if (fty) {
            fsc_lex_next(c);
            if (c->tok == FT_ID) {
                char fnm[64]; memcpy(fnm, c->id, sizeof(fnm)); fsc_lex_next(c);
                if (c->tok == FT_LPAR) { fsc_v5_parse_fn_def(c, fty, fnm); continue; }
            }
            continue;
        }
        uint8_t kind = 0;
        if (c->tok == FT_ID && (strcmp(c->id, "attribute") == 0 || (c->stage == FSC_STAGE_VP && strcmp(c->id, "in") == 0))) { kind = FSC_VK_ATTR; fsc_lex_next(c); }
        else if (c->tok == FT_ID && strcmp(c->id, "uniform") == 0) { kind = FSC_VK_UNIF; fsc_lex_next(c); }
        else if (c->tok == FT_ID && (strcmp(c->id, "varying") == 0 || (c->stage == FSC_STAGE_VP && strcmp(c->id, "out") == 0) || (c->stage == FSC_STAGE_FP && strcmp(c->id, "in") == 0))) { kind = FSC_VK_VARY; fsc_lex_next(c); }
        else if (c->tok == FT_ID && c->stage == FSC_STAGE_FP && strcmp(c->id, "out") == 0) { kind = FSC_VK_OUT; fsc_lex_next(c); }
        else { fsc_lex_next(c); continue; }
        _skip_qual(c); int ty = (c->tok == FT_ID) ? fsc_parse_type(c->id) : 0;
        if (kind == FSC_VK_UNIF && !ty && c->tok == FT_ID) { fsc_lex_next(c); if (c->tok == FT_LBRC) { _parse_ubo(c, (uint8_t)(bind >= 0 ? bind : 1)); continue; } }
        if (!ty) { c->err = -3; return -1; }
        fsc_lex_next(c); if (c->tok != FT_ID) { c->err = -3; return -1; }
        fsc_var_t v; memset(&v, 0, sizeof(v)); snprintf(v.name, sizeof(v.name), "%.31s", c->id);
        v.kind = (ty >= FSC_TY_SAMP2D) ? FSC_VK_SAMP : kind; v.type = (uint8_t)ty; fsc_lex_next(c);
        uint32_t alen = 1U;
        if (c->tok == FT_LBRK) { fsc_lex_next(c); alen = (uint32_t)c->num; v.arr_len = (uint8_t)alen; fsc_lex_next(c); if (c->tok == FT_RBRK) fsc_lex_next(c); }
        if (c->tok == FT_SEMI) fsc_lex_next(c);
        if (v.kind == FSC_VK_ATTR && o->n_attrs < 8) { v.slot = (uint16_t)(loc >= 0 ? loc : (int)o->n_attrs); o->attrs[o->n_attrs++] = v; }
        else if (v.kind == FSC_VK_SAMP && o->n_unifs < 32) { v.slot = (uint16_t)(bind >= 0 ? bind : (int)n_samps++); o->unifs[o->n_unifs++] = v; }
        else if (v.kind == FSC_VK_UNIF && o->n_unifs < 32) {
            uint32_t nfl = _ty_nfl(ty), al = (nfl >= 4U || alen > 1U) ? 16U : (nfl == 2U ? 8U : 4U);
            uint32_t off = (o->cb0_bytes + al - 1U) & ~(al - 1U), estr = (alen > 1U && nfl < 4U) ? 16U : nfl * 4U;
            if (off + alen * estr > 1024U) { c->err = -4; return -1; }
            v.slot = (uint16_t)off; o->cb0_bytes = off + alen * estr; o->unifs[o->n_unifs++] = v;
        } else if (v.kind == FSC_VK_VARY && o->n_varys < 8) {
            uint16_t slot = (uint16_t)(loc >= 0 ? loc : (int)o->n_varys);
            if (c->stage == FSC_STAGE_FP && c->vp_ref)
                for (uint32_t i = 0; i < c->vp_ref->n_varys; i++) if (strcmp(c->vp_ref->varys[i].name, v.name) == 0) { slot = c->vp_ref->varys[i].slot; break; }
            v.slot = slot; o->varys[o->n_varys++] = v;
        } else if (v.kind == FSC_VK_OUT) { uint32_t rt = (loc >= 0 && loc < 4) ? (uint32_t)loc : 0U; v.slot = (uint16_t)rt; o->mrt_mask |= (1U << rt); }
        if (c->n_vars < FSC_MAX_VARS) c->vars[c->n_vars++] = v;
    }
    return 0;
}

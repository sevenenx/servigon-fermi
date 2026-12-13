/* libgles2_prog.c - Real GLSL ES 1.00 JIT Shaders, Programs & Uniforms on GF108M */
#include "gles_fermi_internal.h"
#include <GLES2/gl2.h>

#include <stdlib.h>
#include <string.h>

GLuint glCreateShader(GLenum type) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c) return 0;
    uint32_t id = (c->next_shdr++ % (FGL_MAX_SHDRS - 1)) + 1;
    free(c->shdrs[id].src); free(c->shdrs[id].prog);
    memset(&c->shdrs[id], 0, sizeof(c->shdrs[id]));
    c->shdrs[id].type = type;
    return id;
}

void glShaderSource(GLuint s, GLsizei count, const GLchar *const *str, const GLint *len) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || s == 0 || s >= FGL_MAX_SHDRS || !str) return;
    size_t tot = 0;
    for (GLsizei i = 0; i < count; i++)
        tot += (len && len[i] >= 0) ? (size_t)len[i] : strlen(str[i]);
    char *buf = (char *)malloc(tot + 1U);
    if (!buf) return;
    size_t pos = 0;
    for (GLsizei i = 0; i < count; i++) {
        size_t n = (len && len[i] >= 0) ? (size_t)len[i] : strlen(str[i]);
        memcpy(buf + pos, str[i], n); pos += n;
    }
    buf[pos] = '\0';
    free(c->shdrs[s].src); c->shdrs[s].src = buf;
}

void glCompileShader(GLuint s) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || s == 0 || s >= FGL_MAX_SHDRS || !c->shdrs[s].src) return;
    if (c->shdrs[s].type == GL_VERTEX_SHADER) {
        if (!c->shdrs[s].prog) c->shdrs[s].prog = (fsc_prog_t *)calloc(1, sizeof(fsc_prog_t));
        if (c->shdrs[s].prog && fsc_compile_glsl(c->shdrs[s].src, FSC_STAGE_VP, NULL, c->shdrs[s].prog) == 0)
            c->shdrs[s].compiled = 1;
    } else {
        c->shdrs[s].compiled = 1; /* Final FP compile uses vp_ref at glLinkProgram */
    }
}

void glGetShaderiv(GLuint s, GLenum p, GLint *v) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!v) return;
    if (p == GL_COMPILE_STATUS) *v = (c && s < FGL_MAX_SHDRS && c->shdrs[s].compiled) ? GL_TRUE : GL_FALSE;
    else *v = 0;
}
void glGetShaderInfoLog(GLuint s, GLsizei maxl, GLsizei *len, GLchar *log) {
    (void)s; if (len) *len = 0; if (log && maxl > 0) log[0] = '\0';
}
void glDeleteShader(GLuint s) { (void)s; }

GLuint glCreateProgram(void) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c) return 0;
    uint32_t id = (c->next_prog++ % (FGL_MAX_PROGS - 1)) + 1;
    free(c->progs[id].vp); free(c->progs[id].fp);
    memset(&c->progs[id], 0, sizeof(c->progs[id]));
    return id;
}
void glAttachShader(GLuint p, GLuint s) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || p == 0 || p >= FGL_MAX_PROGS || s == 0 || s >= FGL_MAX_SHDRS) return;
    if (c->shdrs[s].type == GL_VERTEX_SHADER) c->progs[p].vs_id = s;
    else c->progs[p].fs_id = s;
}
void glBindAttribLocation(GLuint p, GLuint idx, const GLchar *name) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || p == 0 || p >= FGL_MAX_PROGS || idx >= 8 || !name) return;
    strncpy(c->progs[p].attr_bind[idx], name, 31);
}

static void _add_unifs(fgl_prog_t *pr, const fsc_prog_t *sp, int is_fp) {
    for (uint32_t i = 0; i < sp->n_unifs; i++) {
        int idx = -1;
        for (uint32_t j = 0; j < pr->n_unifs; j++)
            if (strcmp(pr->unifs[j].name, sp->unifs[i].name) == 0) { idx = (int)j; break; }
        if (idx < 0 && pr->n_unifs < 32) {
            idx = (int)pr->n_unifs++;
            strncpy(pr->unifs[idx].name, sp->unifs[i].name, 31);
            pr->unifs[idx].vp_off = -1; pr->unifs[idx].fp_off = -1;
            pr->unifs[idx].type = sp->unifs[i].type;
        }
        if (idx >= 0) {
            if (is_fp) pr->unifs[idx].fp_off = (int16_t)sp->unifs[i].slot;
            else pr->unifs[idx].vp_off = (int16_t)sp->unifs[i].slot;
        }
    }
}

void glLinkProgram(GLuint p) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || p == 0 || p >= FGL_MAX_PROGS) return;
    fgl_prog_t *pr = &c->progs[p];
    fgl_shader_t *vs = (pr->vs_id < FGL_MAX_SHDRS) ? &c->shdrs[pr->vs_id] : NULL;
    fgl_shader_t *fs = (pr->fs_id < FGL_MAX_SHDRS) ? &c->shdrs[pr->fs_id] : NULL;
    if (!vs || !fs || !vs->src || !fs->src) { pr->linked = 1; return; }
    free(pr->vp); free(pr->fp);
    pr->vp = (fsc_prog_t *)calloc(1, sizeof(fsc_prog_t));
    pr->fp = (fsc_prog_t *)calloc(1, sizeof(fsc_prog_t));
    if (fsc_compile_glsl(vs->src, FSC_STAGE_VP, NULL, pr->vp) == 0 &&
        fsc_compile_glsl(fs->src, FSC_STAGE_FP, pr->vp, pr->fp) == 0) {
        if (fermi_load_code(c->gpu, pr->vp->bin, pr->vp->bytes, &pr->vp_off) == 0 &&
            fermi_load_code(c->gpu, pr->fp->bin, pr->fp->bytes, &pr->fp_off) == 0) {
            pr->vp_gpr = pr->vp->gpr; pr->fp_gpr = pr->fp->gpr;
            pr->n_unifs = 0;
            _add_unifs(pr, pr->vp, 0);
            _add_unifs(pr, pr->fp, 1);
            pr->use_custom = (pr->vp->n_varys > 0 || pr->fp->n_unifs > 0);
            pr->linked = 1;
        }
    }
}
void glGetProgramiv(GLuint p, GLenum pn, GLint *v) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!v) return;
    if (pn == GL_LINK_STATUS) *v = (c && p < FGL_MAX_PROGS && c->progs[p].linked) ? GL_TRUE : GL_FALSE;
    else *v = 0;
}
void glGetProgramInfoLog(GLuint p, GLsizei maxl, GLsizei *len, GLchar *log) {
    (void)p; if (len) *len = 0; if (log && maxl > 0) log[0] = '\0';
}
void glUseProgram(GLuint p) { fgl_ctx_t *c = fgl_get_current_ctx(); if (c && p < FGL_MAX_PROGS) c->cur_prog = p; }
void glDeleteProgram(GLuint p) { (void)p; }

GLint glGetAttribLocation(GLuint p, const GLchar *name) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || p == 0 || p >= FGL_MAX_PROGS || !name || !c->progs[p].vp) return -1;
    const fsc_var_t *a = fsc_find_attr(c->progs[p].vp, name);
    return a ? (GLint)a->slot : -1;
}

GLint glGetUniformLocation(GLuint p, const GLchar *name) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || !name) return -1;
    if (p > 0 && p < FGL_MAX_PROGS && c->progs[p].use_custom) {
        for (uint32_t i = 0; i < c->progs[p].n_unifs; i++)
            if (strcmp(c->progs[p].unifs[i].name, name) == 0) return (GLint)(100U + i);
        return -1;
    }
    if (strcmp(name, "u_mvp") == 0) return 1;
    if (strcmp(name, "u_model") == 0) return 2;
    if (strcmp(name, "u_tex_weight") == 0) return 3;
    if (strcmp(name, "u_specular") == 0) return 4;
    if (strcmp(name, "u_alpha") == 0) return 5;
    if (strcmp(name, "u_light") == 0) return 6;
    if (strcmp(name, "u_cam") == 0) return 7;
    return -1;
}

static void _set_u(fgl_ctx_t *c, GLint loc, const float *v, int n) {
    if (!c || loc < 100 || c->cur_prog == 0 || c->cur_prog >= FGL_MAX_PROGS) return;
    fgl_prog_t *pr = &c->progs[c->cur_prog];
    uint32_t i = (uint32_t)(loc - 100);
    if (i >= pr->n_unifs || pr->unifs[i].type == FSC_TY_SAMP2D) return;
    if (pr->unifs[i].vp_off >= 0 && pr->unifs[i].vp_off / 4 + n <= 64)
        memcpy(&pr->vp_cb0[pr->unifs[i].vp_off / 4], v, (size_t)n * 4U);
    if (pr->unifs[i].fp_off >= 0 && pr->unifs[i].fp_off / 4 + n <= 64)
        memcpy(&pr->fp_cb0[pr->unifs[i].fp_off / 4], v, (size_t)n * 4U);
}

void glUniform1i(GLint loc, GLint v0) { float f = (float)v0; _set_u(fgl_get_current_ctx(), loc, &f, 1); }
void glUniform1f(GLint loc, GLfloat v0) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    if (loc >= 100) { _set_u(c, loc, &v0, 1); return; }
    if (loc == 3) c->u_tex_weight = v0; else if (loc == 4) c->u_specular = v0; else if (loc == 5) c->u_alpha = v0;
}
void glUniform2f(GLint l, GLfloat x, GLfloat y) { float v[2] = { x, y }; _set_u(fgl_get_current_ctx(), l, v, 2); }
void glUniform3f(GLint l, GLfloat x, GLfloat y, GLfloat z) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    if (l >= 100) { float v[3] = { x, y, z }; _set_u(c, l, v, 3); return; }
    if (l == 6) { c->u_light[0] = x; c->u_light[1] = y; c->u_light[2] = z; }
    else if (l == 7) { c->u_cam[0] = x; c->u_cam[1] = y; c->u_cam[2] = z; }
}
void glUniform4f(GLint l, GLfloat x, GLfloat y, GLfloat z, GLfloat w) { float v[4] = { x, y, z, w }; _set_u(fgl_get_current_ctx(), l, v, 4); }
void glUniform2fv(GLint l, GLsizei n, const GLfloat *v) { (void)n; if (v) _set_u(fgl_get_current_ctx(), l, v, 2); }
void glUniform3fv(GLint l, GLsizei n, const GLfloat *v) { (void)n; if (v) _set_u(fgl_get_current_ctx(), l, v, 3); }
void glUniform4fv(GLint l, GLsizei n, const GLfloat *v) { (void)n; if (v) _set_u(fgl_get_current_ctx(), l, v, 4); }
void glUniformMatrix3fv(GLint l, GLsizei n, GLboolean tr, const GLfloat *v) {
    (void)n; if (!v) return; float m[12] = { 0 };
    for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) m[r * 4 + k] = tr ? v[r * 3 + k] : v[k * 3 + r];
    _set_u(fgl_get_current_ctx(), l, m, 12);
}
void glUniformMatrix4fv(GLint l, GLsizei n, GLboolean tr, const GLfloat *v) {
    (void)n; fgl_ctx_t *c = fgl_get_current_ctx(); if (!c || !v) return;
    if (l >= 100) {
        float m[16];
        for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) m[r * 4 + k] = tr ? v[r * 4 + k] : v[k * 4 + r];
        _set_u(c, l, m, 16); return;
    }
    if (l == 1) memcpy(c->u_mvp, v, 64); else if (l == 2) memcpy(c->u_model, v, 64);
}

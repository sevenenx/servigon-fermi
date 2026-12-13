/* libgl_imm.c - OpenGL Immediate Mode (glBegin/glEnd) & VRAM-Resident Display Lists */
#include "libgl_internal.h"
#include <GL/gl.h>

#include <stdlib.h>
#include <string.h>

#define FGLX_IMM_CAP (4U * 1024U * 1024U)

static void _push_v(fglx_ctx_t *c, const fglx_vtx_t *v) {
    if (c->rec_n >= c->rec_cap) {
        c->rec_cap = c->rec_cap ? c->rec_cap * 2U : 1024U;
        c->rec_v = (fglx_vtx_t *)realloc(c->rec_v, (size_t)c->rec_cap * sizeof(fglx_vtx_t));
    }
    if (c->rec_v) c->rec_v[c->rec_n++] = *v;
}

static void _transpose4(uint32_t dst[16], const float src[16]) {
    float t[16];
    for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) t[r * 4 + k] = src[k * 4 + r];
    memcpy(dst, t, 64);
}

void fglx_queue_vbo(fglx_ctx_t *c, uint64_t va, uint32_t vbytes, uint32_t vcnt,
                    const float *mat_override) {
    if (!c || !va || vcnt == 0 || c->n_draws >= FGLX_MAX_DRAWS) return;
    float mvp[16];
    fglx_cm_mul(mvp, c->proj[c->proj_top], c->mv[c->mv_top]);
    uint32_t di = c->n_draws++;
    _transpose4(&c->cb_vp[di][0], mvp);
    _transpose4(&c->cb_vp[di][16], c->mv[c->mv_top]);
    float lit_f = c->lighting_on ? 1.0f : 0.0f;
    const float *mc = mat_override ? mat_override : c->mat_col;
    memcpy(&c->cb_fp[di][0], c->light0_pos, 16);
    memcpy(&c->cb_fp[di][4], mc, 16);
    memcpy(&c->cb_fp[di][8], &lit_f, 4);

    fermi_3d_draw_t *d = &c->draws[di];
    memset(d, 0, sizeof(*d));
    d->mesh = (fermi_mesh_t){ va, vbytes, 0, 0, 0 };
    d->first_vtx = 0; d->vtx_count = vcnt; d->v_stride = 64;
    d->vp_off = c->ffp_vp_off; d->vp_gpr = c->ffp_vp_gpr;
    d->fp_off = c->ffp_fp_off; d->fp_gpr = c->ffp_fp_gpr;
    d->vp_cb0 = c->cb_vp[di]; d->vp_cb0_words = 32;
    d->fp_cb0 = c->cb_fp[di]; d->fp_cb0_words = 12;
    d->tex_slot = c->default_tex;
    d->flags = c->flags;
    c->dirty = 1;
}

static void _flush_prim_to_tris(fglx_ctx_t *c) {
    uint32_t start = c->prim_start, cnt = c->rec_n - start;
    if (cnt < 3) { c->rec_n = start; return; }
    if (c->begin_mode == GL_TRIANGLES) {
        c->rec_n = start + (cnt / 3U) * 3U;
        return;
    }
    fglx_vtx_t *src = (fglx_vtx_t *)malloc((size_t)cnt * sizeof(fglx_vtx_t));
    if (!src) { c->rec_n = start; return; }
    memcpy(src, c->rec_v + start, (size_t)cnt * sizeof(fglx_vtx_t));
    c->rec_n = start;

    if (c->begin_mode == GL_QUADS) {
        for (uint32_t i = 0; i + 3U < cnt; i += 4U) {
            _push_v(c, &src[i]); _push_v(c, &src[i + 1]); _push_v(c, &src[i + 2]);
            _push_v(c, &src[i]); _push_v(c, &src[i + 2]); _push_v(c, &src[i + 3]);
        }
    } else if (c->begin_mode == GL_QUAD_STRIP) {
        for (uint32_t i = 0; i + 3U < cnt; i += 2U) {
            _push_v(c, &src[i]); _push_v(c, &src[i + 1]); _push_v(c, &src[i + 3]);
            _push_v(c, &src[i]); _push_v(c, &src[i + 3]); _push_v(c, &src[i + 2]);
        }
    } else if (c->begin_mode == GL_TRIANGLE_STRIP) {
        for (uint32_t i = 0; i + 2U < cnt; i++) {
            if (i & 1U) { _push_v(c, &src[i + 1]); _push_v(c, &src[i]); _push_v(c, &src[i + 2]); }
            else        { _push_v(c, &src[i]); _push_v(c, &src[i + 1]); _push_v(c, &src[i + 2]); }
        }
    } else if (c->begin_mode == GL_TRIANGLE_FAN || c->begin_mode == GL_POLYGON) {
        for (uint32_t i = 1; i + 1U < cnt; i++) {
            _push_v(c, &src[0]); _push_v(c, &src[i]); _push_v(c, &src[i + 1]);
        }
    }
    free(src);
}

void glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) {
    fglx_ctx_t *c = fglx_cur(); if (c) { c->cur_nrm[0] = nx; c->cur_nrm[1] = ny; c->cur_nrm[2] = nz; }
}
void glColor3f(GLfloat r, GLfloat g, GLfloat b) {
    fglx_ctx_t *c = fglx_cur(); if (c) { c->cur_col[0] = r; c->cur_col[1] = g; c->cur_col[2] = b; c->cur_col[3] = 1.0f; }
}
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    fglx_ctx_t *c = fglx_cur(); if (c) { c->cur_col[0] = r; c->cur_col[1] = g; c->cur_col[2] = b; c->cur_col[3] = a; }
}
void glColor3fv(const GLfloat *v) { if (v) glColor3f(v[0], v[1], v[2]); }
void glColor4fv(const GLfloat *v) { if (v) glColor4f(v[0], v[1], v[2], v[3]); }
void glTexCoord2f(GLfloat u, GLfloat v) { fglx_ctx_t *c = fglx_cur(); if (c) { c->cur_uv[0] = u; c->cur_uv[1] = v; } }

void glVertex3f(GLfloat x, GLfloat y, GLfloat z) {
    fglx_ctx_t *c = fglx_cur(); if (!c || !c->in_begin) return;
    fglx_vtx_t v = {
        { x, y, z, 1.0f }, { c->cur_nrm[0], c->cur_nrm[1], c->cur_nrm[2], 0.0f },
        { c->cur_col[0], c->cur_col[1], c->cur_col[2], c->cur_col[3] },
        { c->cur_uv[0], c->cur_uv[1], 0.0f, 0.0f }
    };
    _push_v(c, &v);
}
void glVertex2f(GLfloat x, GLfloat y) { glVertex3f(x, y, 0.0f); }
void glVertex3d(GLdouble x, GLdouble y, GLdouble z) { glVertex3f((float)x, (float)y, (float)z); }

void glBegin(GLenum mode) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    c->in_begin = 1; c->begin_mode = mode;
    if (!c->cur_list) c->rec_n = 0;
    c->prim_start = c->rec_n;
}
void glEnd(void) {
    fglx_ctx_t *c = fglx_cur(); if (!c || !c->in_begin) return;
    c->in_begin = 0;
    _flush_prim_to_tris(c);
    if (!c->cur_list && c->rec_n > 0) {
        size_t vb = (size_t)c->rec_n * sizeof(fglx_vtx_t);
        if (!c->imm_va) c->imm_va = fermi_alloc(c->gpu, FGLX_IMM_CAP, 4096, 0);
        if (c->imm_va && c->imm_pos + vb <= FGLX_IMM_CAP) {
            uint64_t va = c->imm_va + c->imm_pos;
            fermi_write(c->gpu, va, c->rec_v, vb);
            c->imm_pos = (c->imm_pos + vb + 255U) & ~255U;
            fglx_queue_vbo(c, va, (uint32_t)vb, c->rec_n, NULL);
        }
        c->rec_n = 0;
    }
}

GLuint glGenLists(GLsizei range) {
    fglx_ctx_t *c = fglx_cur(); if (!c || range <= 0) return 0;
    uint32_t base = c->next_list;
    if (base + (uint32_t)range >= FGLX_MAX_LISTS) return 0;
    c->next_list += (uint32_t)range;
    return base;
}
void glDeleteLists(GLuint list, GLsizei range) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    for (GLsizei i = 0; i < range; i++) {
        uint32_t id = list + (uint32_t)i;
        if (id > 0 && id < FGLX_MAX_LISTS && c->lists[id].gpu_va) {
            fermi_free(c->gpu, c->lists[id].gpu_va);
            memset(&c->lists[id], 0, sizeof(c->lists[0]));
        }
    }
}
void glNewList(GLuint list, GLenum mode) {
    fglx_ctx_t *c = fglx_cur(); if (!c || list == 0 || list >= FGLX_MAX_LISTS) return;
    c->cur_list = list; c->cur_list_exec = (mode == GL_COMPILE_AND_EXECUTE);
    c->cur_list_has_mat = 0; c->rec_n = 0;
}
void glEndList(void) {
    fglx_ctx_t *c = fglx_cur(); if (!c || !c->cur_list) return;
    uint32_t id = c->cur_list; c->cur_list = 0;
    fglx_list_t *ls = &c->lists[id];
    if (ls->gpu_va) fermi_free(c->gpu, ls->gpu_va);
    memset(ls, 0, sizeof(*ls));
    if (c->rec_n > 0) {
        size_t vb = (size_t)c->rec_n * sizeof(fglx_vtx_t);
        ls->gpu_va = fermi_alloc(c->gpu, vb, 256, 0);
        if (ls->gpu_va) {
            fermi_write(c->gpu, ls->gpu_va, c->rec_v, vb);
            ls->v_bytes = (uint32_t)vb; ls->v_count = c->rec_n;
            memcpy(ls->mat_col, c->cur_list_mat, 16);
            ls->has_mat = c->cur_list_has_mat; ls->valid = 1;
        }
    }
    c->rec_n = 0;
    if (c->cur_list_exec && ls->valid)
        fglx_queue_vbo(c, ls->gpu_va, ls->v_bytes, ls->v_count, ls->has_mat ? ls->mat_col : NULL);
}
void glCallList(GLuint list) {
    fglx_ctx_t *c = fglx_cur();
    if (!c || list == 0 || list >= FGLX_MAX_LISTS || !c->lists[list].valid) return;
    fglx_list_t *ls = &c->lists[list];
    fglx_queue_vbo(c, ls->gpu_va, ls->v_bytes, ls->v_count, ls->has_mat ? ls->mat_col : NULL);
}

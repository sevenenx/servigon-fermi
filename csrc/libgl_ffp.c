/* libgl_ffp.c - OpenGL 1.x/2.1 Matrix Stack, Lighting, State & ReadPixels */
#include "libgl_core33.h"
#include <GL/gl.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void fglx_cm_ident(float m[16]) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1.0f; }

void fglx_cm_mul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            r[col * 4 + row] = a[0*4 + row]*b[col*4 + 0] + a[1*4 + row]*b[col*4 + 1]
                             + a[2*4 + row]*b[col*4 + 2] + a[3*4 + row]*b[col*4 + 3];
    memcpy(out, r, 64);
}

static float *_cur_mat(fglx_ctx_t *c) {
    return (c->mat_mode == GL_PROJECTION) ? c->proj[c->proj_top] : c->mv[c->mv_top];
}

const GLubyte *glGetString(GLenum name) {
    if (name == GL_VENDOR) return (const GLubyte *)"Fermi-Servigon";
    if (name == GL_RENDERER) return (const GLubyte *)"NVIDIA GF108M (NVS 5400M, 0x9197 v4.0)";
    if (name == GL_VERSION) return (const GLubyte *)"4.5 (Core Profile) Fermi-Servigon 4.0";
    if (name == GL_SHADING_LANGUAGE_VERSION) return (const GLubyte *)"4.50";
    if (name == GL_EXTENSIONS) return (const GLubyte *)"GL_ARB_vertex_array_object GL_ARB_uniform_buffer_object GL_ARB_framebuffer_object GL_ARB_draw_instanced GL_ARB_compute_shader GL_ARB_shader_storage_buffer_object GL_ARB_buffer_storage GL_ARB_texture_storage GL_ARB_texture_float GL_EXT_texture_compression_s3tc GL_ARB_texture_compression_rgtc GL_ARB_sync GL_ARB_timer_query GL_KHR_debug";
    return (const GLubyte *)"";
}
GLenum glGetError(void) { return GL_NO_ERROR; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && w > 0 && h > 0) { k->vp_w = (uint32_t)w; k->vp_h = (uint32_t)h; } }
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
void glClearDepth(GLclampd d) { (void)d; }
void glDepthFunc(GLenum f) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) k->depth_func = f; }
void glCullFace(GLenum m) { (void)m; }
void glFrontFace(GLenum m) { (void)m; }
void glShadeModel(GLenum m) { (void)m; }
void glBlendFunc(GLenum s, GLenum d) { (void)s; (void)d; }
void glFlush(void) { fglx_flush_frame(fglx_cur()); }
void glFinish(void) { fglx_ctx_t *c = fglx_cur(); if (c) { fglx_flush_frame(c); fermi_sync(c->gpu, NULL, NULL); } }

void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) {
    fglx_ctx_t *c = fglx_cur();
    if (c) { c->clear_col[0] = r; c->clear_col[1] = g; c->clear_col[2] = b; c->clear_col[3] = a; }
}
void glClear(GLbitfield mask) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    c->n_draws = 0; c->imm_pos = 0;
    if (c->core) c->core->n_adv = 0;
    c->clear_mask = ((mask & GL_COLOR_BUFFER_BIT) ? 0x3C : 0) | ((mask & GL_DEPTH_BUFFER_BIT) ? 0x01 : 0)
                  | ((mask & GL_STENCIL_BUFFER_BIT) ? 0x02 : 0);
    c->dirty = 1;
}
void glEnable(GLenum cap) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    if (cap == GL_CULL_FACE) c->flags |= 1U;
    else if (cap == GL_BLEND) c->flags |= 2U;
    else if (cap == GL_DEPTH_TEST) c->flags |= 4U;
    else if (cap == GL_LIGHTING) c->lighting_on = 1;
    else if (cap == GL_STENCIL_TEST) { fgl_core_t *k = fgl_core_get(c); if (k) k->stencil_en = 1; }
}
void glDisable(GLenum cap) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    if (cap == GL_CULL_FACE) c->flags &= ~1U;
    else if (cap == GL_BLEND) c->flags &= ~2U;
    else if (cap == GL_DEPTH_TEST) c->flags &= ~4U;
    else if (cap == GL_LIGHTING) c->lighting_on = 0;
    else if (cap == GL_STENCIL_TEST) { fgl_core_t *k = fgl_core_get(c); if (k) k->stencil_en = 0; }
}
void glDepthMask(GLboolean f) { fglx_ctx_t *c = fglx_cur(); if (c) { if (f) c->flags |= 8U; else c->flags &= ~8U; } }

void glMatrixMode(GLenum mode) { fglx_ctx_t *c = fglx_cur(); if (c) c->mat_mode = mode; }
void glLoadIdentity(void) { fglx_ctx_t *c = fglx_cur(); if (c) fglx_cm_ident(_cur_mat(c)); }
void glLoadMatrixf(const GLfloat *m) { fglx_ctx_t *c = fglx_cur(); if (c && m) memcpy(_cur_mat(c), m, 64); }
void glMultMatrixf(const GLfloat *m) { fglx_ctx_t *c = fglx_cur(); if (c && m) { float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, m); } }

void glPushMatrix(void) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    if (c->mat_mode == GL_PROJECTION && c->proj_top < 15) { memcpy(c->proj[c->proj_top + 1], c->proj[c->proj_top], 64); c->proj_top++; }
    else if (c->mat_mode != GL_PROJECTION && c->mv_top < 31) { memcpy(c->mv[c->mv_top + 1], c->mv[c->mv_top], 64); c->mv_top++; }
}
void glPopMatrix(void) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    if (c->mat_mode == GL_PROJECTION && c->proj_top > 0) c->proj_top--;
    else if (c->mat_mode != GL_PROJECTION && c->mv_top > 0) c->mv_top--;
}

void glFrustum(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    float m[16] = { 0 };
    m[0] = (float)(2.0*n/(r-l)); m[5] = (float)(2.0*n/(t-b));
    m[8] = (float)((r+l)/(r-l)); m[9] = (float)((t+b)/(t-b));
    m[10] = (float)(-(f+n)/(f-n)); m[11] = -1.0f; m[14] = (float)(-2.0*f*n/(f-n));
    float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, m);
}
void glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    float m[16] = { 0 };
    m[0] = (float)(2.0/(r-l)); m[5] = (float)(2.0/(t-b)); m[10] = (float)(-2.0/(f-n));
    m[12] = (float)(-(r+l)/(r-l)); m[13] = (float)(-(t+b)/(t-b)); m[14] = (float)(-(f+n)/(f-n)); m[15] = 1.0f;
    float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, m);
}
void glTranslatef(GLfloat x, GLfloat y, GLfloat z) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    float t[16]; fglx_cm_ident(t); t[12] = x; t[13] = y; t[14] = z;
    float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, t);
}
void glScalef(GLfloat x, GLfloat y, GLfloat z) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    float s[16]; fglx_cm_ident(s); s[0] = x; s[5] = y; s[10] = z;
    float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, s);
}
void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z) {
    fglx_ctx_t *c = fglx_cur(); if (!c) return;
    float l = sqrtf(x*x + y*y + z*z); if (l < 1e-6f) return;
    x /= l; y /= l; z /= l;
    float rad = angle * (float)M_PI / 180.0f, cs = cosf(rad), sn = sinf(rad), ic = 1.0f - cs;
    float r[16] = {
        x*x*ic+cs,  y*x*ic+z*sn, z*x*ic-y*sn, 0,
        x*y*ic-z*sn, y*y*ic+cs,  z*y*ic+x*sn, 0,
        x*z*ic+y*sn, y*z*ic-x*sn, z*z*ic+cs,  0,
        0,           0,           0,          1
    };
    float *cur = _cur_mat(c); fglx_cm_mul(cur, cur, r);
}

void glLightfv(GLenum light, GLenum pname, const GLfloat *p) {
    fglx_ctx_t *c = fglx_cur();
    if (!c || !p || light != GL_LIGHT0 || pname != GL_POSITION) return;
    memcpy(c->light0_pos, p, 16);
}
void glMaterialfv(GLenum face, GLenum pname, const GLfloat *p) {
    (void)face; fglx_ctx_t *c = fglx_cur();
    if (!c || !p) return;
    if (pname == GL_AMBIENT_AND_DIFFUSE || pname == GL_DIFFUSE) {
        if (c->cur_list) { memcpy(c->cur_list_mat, p, 16); c->cur_list_has_mat = 1; }
        else memcpy(c->mat_col, p, 16);
    }
}

void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum ty, GLvoid *px) {
    (void)fmt; (void)ty; fglx_ctx_t *c = fglx_cur();
    if (!c || !px || !c->st3d_ready || !c->raw_buf || w <= 0 || h <= 0) return;
    fglx_flush_frame(c);
    fermi_3d_read_rgba(c->gpu, &c->st3d, c->raw_buf);
    for (GLsizei row = 0; row < h; row++) {
        int sy = y + row;
        if (sy < 0 || (uint32_t)sy >= c->win_h || x < 0 || (uint32_t)x >= c->win_w) continue;
        size_t cw = ((uint32_t)(x + w) <= c->win_w) ? (size_t)w : (size_t)(c->win_w - (uint32_t)x);
        memcpy((uint8_t *)px + (size_t)row * (size_t)w * 4U, c->raw_buf + ((size_t)sy * c->rt_w + (size_t)x) * 4U, cw * 4U);
    }
}

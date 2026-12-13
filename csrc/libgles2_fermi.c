/* libgles2_fermi.c - Drop-in OpenGL ES 2.0 (Buffers, Textures, FBOs, Draw -> GF108M) */
#include "gles_fermi_internal.h"
#include <GLES2/gl2.h>

#include <stdlib.h>
#include <string.h>

const GLubyte *glGetString(GLenum name) {
    if (name == GL_VENDOR) return (const GLubyte *)"Fermi-Servigon";
    if (name == GL_RENDERER) return (const GLubyte *)"NVIDIA GF108M (NVS 5400M, 0x9197 v4.0)";
    if (name == GL_VERSION) return (const GLubyte *)"OpenGL ES 3.0 Fermi-Servigon 4.0";
    if (name == GL_SHADING_LANGUAGE_VERSION) return (const GLubyte *)"OpenGL ES GLSL ES 3.00";
    if (name == GL_EXTENSIONS) return (const GLubyte *)"GL_OES_EGL_image GL_OES_EGL_image_external GL_EXT_texture_format_BGRA8888 GL_OES_texture_float GL_EXT_color_buffer_float";
    return (const GLubyte *)"";
}
GLenum glGetError(void) { return GL_NO_ERROR; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
void glClearDepthf(GLfloat d) { (void)d; }
void glDepthFunc(GLenum f) { (void)f; }
void glCullFace(GLenum m) { (void)m; }
void glFrontFace(GLenum m) { (void)m; }
void glBlendFunc(GLenum s, GLenum d) { (void)s; (void)d; }
void glFlush(void) { fgl_flush_frame(fgl_get_current_ctx()); }
void glFinish(void) { fgl_ctx_t *c = fgl_get_current_ctx(); if (c) { fgl_flush_frame(c); fermi_sync(c->gpu, NULL, NULL); } }

void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (c) { c->clear_col[0] = r; c->clear_col[1] = g; c->clear_col[2] = b; c->clear_col[3] = a; }
}
void glClear(GLbitfield mask) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    c->n_queue = 0; c->n_cdraws = 0; c->scratch_vbo_pos = 0; c->scratch_ibo_pos = 0;
    c->clear_mask = ((mask & GL_COLOR_BUFFER_BIT) ? 0x3C : 0) | ((mask & GL_DEPTH_BUFFER_BIT) ? 0x01 : 0);
    c->dirty = 1;
}
void glEnable(GLenum cap) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    if (cap == GL_CULL_FACE) c->flags |= 1U; else if (cap == GL_BLEND) c->flags |= 2U; else if (cap == GL_DEPTH_TEST) c->flags |= 4U;
}
void glDisable(GLenum cap) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    if (cap == GL_CULL_FACE) c->flags &= ~1U; else if (cap == GL_BLEND) c->flags &= ~2U; else if (cap == GL_DEPTH_TEST) c->flags &= ~4U;
}
void glDepthMask(GLboolean f) { fgl_ctx_t *c = fgl_get_current_ctx(); if (c) { if (f) c->flags |= 8U; else c->flags &= ~8U; } }

void glGenBuffers(GLsizei n, GLuint *bs) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    for (GLsizei i = 0; i < n; i++) bs[i] = c ? (c->next_buf++ % (FGL_MAX_OBJS - 1)) + 1 : 0;
}
void glDeleteBuffers(GLsizei n, const GLuint *bs) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c || !bs) return;
    for (GLsizei i = 0; i < n; i++) if (bs[i] > 0 && bs[i] < FGL_MAX_OBJS) {
        if (c->bufs[bs[i]].gpu_va) fermi_free(c->gpu, c->bufs[bs[i]].gpu_va);
        free(c->bufs[bs[i]].cpu_data); memset(&c->bufs[bs[i]], 0, sizeof(c->bufs[0]));
    }
}
void glBindBuffer(GLenum t, GLuint b) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c || b >= FGL_MAX_OBJS) return;
    if (t == GL_ARRAY_BUFFER) c->bound_vbo = b; else if (t == GL_ELEMENT_ARRAY_BUFFER) c->bound_ibo = b;
}
void glBufferData(GLenum t, GLsizeiptr sz, const void *data, GLenum u) {
    (void)u; fgl_ctx_t *c = fgl_get_current_ctx(); if (!c || sz <= 0) return;
    uint32_t id = (t == GL_ARRAY_BUFFER) ? c->bound_vbo : c->bound_ibo;
    if (id == 0 || id >= FGL_MAX_OBJS) return;
    if (c->bufs[id].gpu_va) fermi_free(c->gpu, c->bufs[id].gpu_va);
    free(c->bufs[id].cpu_data);
    c->bufs[id].gpu_va = fermi_alloc(c->gpu, (size_t)sz, 256, 0);
    c->bufs[id].size = (size_t)sz;
    c->bufs[id].cpu_data = (uint8_t *)malloc((size_t)sz);
    if (data && c->bufs[id].cpu_data) memcpy(c->bufs[id].cpu_data, data, (size_t)sz);
    if (data && c->bufs[id].gpu_va) fermi_write(c->gpu, c->bufs[id].gpu_va, data, (size_t)sz);
}
void glBufferSubData(GLenum t, GLintptr off, GLsizeiptr sz, const void *data) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c || !data || sz <= 0) return;
    uint32_t id = (t == GL_ARRAY_BUFFER) ? c->bound_vbo : c->bound_ibo;
    if (id == 0 || id >= FGL_MAX_OBJS || (size_t)(off + sz) > c->bufs[id].size) return;
    if (c->bufs[id].cpu_data) memcpy(c->bufs[id].cpu_data + off, data, (size_t)sz);
    if (c->bufs[id].gpu_va) fermi_write(c->gpu, c->bufs[id].gpu_va + (uint64_t)off, data, (size_t)sz);
}

void glGenTextures(GLsizei n, GLuint *ts) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    for (GLsizei i = 0; i < n; i++) ts[i] = c ? (c->next_tex++ % (FGL_MAX_OBJS - 1)) + 1 : 0;
}
void glDeleteTextures(GLsizei n, const GLuint *ts) { (void)n; (void)ts; }
void glActiveTexture(GLenum t) { (void)t; }
void glBindTexture(GLenum t, GLuint tex) {
    (void)t; fgl_ctx_t *c = fgl_get_current_ctx();
    if (c && tex < FGL_MAX_OBJS) c->bound_tex = tex;
}
void glTexParameteri(GLenum t, GLenum p, GLint v) { (void)t; (void)p; (void)v; }
void glTexImage2D(GLenum t, GLint lvl, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum ty, const void *px) {
    (void)t; (void)lvl; (void)ifmt; (void)b; (void)fmt; (void)ty;
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || c->bound_tex == 0 || c->bound_tex >= FGL_MAX_OBJS) return;
    c->texs[c->bound_tex].width = (uint32_t)w; c->texs[c->bound_tex].height = (uint32_t)h;
    if (px) {
        uint32_t slot = 0;
        if (fermi_3d_upload_tex(c->gpu, &c->st3d, (uint32_t)w, (uint32_t)h, px, 1, &slot) == 0) {
            c->texs[c->bound_tex].tex_slot = slot; c->texs[c->bound_tex].valid = 1;
        }
    }
}

void glGenFramebuffers(GLsizei n, GLuint *fs) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    for (GLsizei i = 0; i < n; i++) fs[i] = c ? (c->next_fbo++ % (FGL_MAX_FBOS - 1)) + 1 : 0;
}
void glDeleteFramebuffers(GLsizei n, const GLuint *fs) { (void)n; (void)fs; }
void glBindFramebuffer(GLenum t, GLuint fbo) {
    (void)t; fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || fbo >= FGL_MAX_FBOS || c->bound_fbo == fbo) return;
    uint32_t prev = c->bound_fbo;
    fgl_flush_frame(c);
    if (prev != 0) fgl_sync_fbo_to_tex(c, prev);
    c->bound_fbo = fbo;
}
void glFramebufferTexture2D(GLenum t, GLenum att, GLenum tt, GLuint tex, GLint lvl) {
    (void)t; (void)att; (void)tt; (void)lvl;
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || c->bound_fbo == 0 || c->bound_fbo >= FGL_MAX_FBOS || tex == 0 || tex >= FGL_MAX_OBJS) return;
    fgl_fbo_t *f = &c->fbos[c->bound_fbo];
    f->tex_id = tex;
    uint32_t tw = c->texs[tex].width ? c->texs[tex].width : 256U;
    uint32_t th = c->texs[tex].height ? c->texs[tex].height : 256U;
    if (!f->ready || f->width != tw || f->height != th) {
        if (fermi_3d_init(c->gpu, &f->st3d, tw, th, c->shader_dir) == 0) {
            f->width = tw; f->height = th; f->ready = 1;
        }
    }
}
GLenum glCheckFramebufferStatus(GLenum t) { (void)t; return GL_FRAMEBUFFER_COMPLETE; }

void glEnableVertexAttribArray(GLuint i) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (c && i < 8) { c->attribs[i].enabled = 1; c->has_attrib_api = 1; }
}
void glDisableVertexAttribArray(GLuint i) { fgl_ctx_t *c = fgl_get_current_ctx(); if (c && i < 8) c->attribs[i].enabled = 0; }
void glVertexAttribPointer(GLuint i, GLint sz, GLenum ty, GLboolean norm, GLsizei st, const void *ptr) {
    (void)norm; fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || i >= 8) return;
    c->attribs[i].size = sz; c->attribs[i].type = ty; c->attribs[i].stride = st;
    c->attribs[i].offset = (uintptr_t)ptr; c->attribs[i].vbo = c->bound_vbo;
    c->has_attrib_api = 1;
}

void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
    fgl_ctx_t *c = fgl_get_current_ctx();
    if (c) fgl_submit_custom_draw(c, mode, 0, first, count, 0, NULL);
}
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
    fgl_ctx_t *c = fgl_get_current_ctx(); if (!c) return;
    if (c->has_attrib_api && c->cur_prog && c->progs[c->cur_prog].use_custom) {
        fgl_submit_custom_draw(c, mode, 1, 0, count, type, indices);
        return;
    }
    if (c->n_queue >= 32 || !c->bound_vbo || !c->bound_ibo) return;
    fermi_3d_obj_t *o = &c->queue[c->n_queue++]; memset(o, 0, sizeof(*o));
    o->mesh = (fermi_mesh_t){ c->bufs[c->bound_vbo].gpu_va, (uint32_t)c->bufs[c->bound_vbo].size,
                              c->bufs[c->bound_ibo].gpu_va, (uint32_t)c->bufs[c->bound_ibo].size, (uint32_t)count };
    memcpy(o->mvp, c->u_mvp, 64); memcpy(o->model, c->u_model, 64);
    o->ambient = c->u_ambient; o->diffuse = c->u_diffuse; o->specular = c->u_specular;
    o->tex_weight = c->u_tex_weight; o->alpha = c->u_alpha;
    o->tex_slot = (c->bound_tex && c->texs[c->bound_tex].valid) ? c->texs[c->bound_tex].tex_slot : c->default_tex;
    o->flags = c->flags; c->dirty = 1;
}

void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum ty, void *px) {
    (void)fmt; (void)ty; fgl_ctx_t *c = fgl_get_current_ctx();
    if (!c || !px || w <= 0 || h <= 0) return;
    fgl_flush_frame(c);
    fermi_3d_state_t *st = (c->bound_fbo && c->fbos[c->bound_fbo].ready) ? &c->fbos[c->bound_fbo].st3d : &c->st3d;
    uint8_t *buf = (uint8_t *)malloc((size_t)st->width * st->height * 4U);
    if (!buf) return;
    fermi_3d_read_rgba(c->gpu, st, buf);
    for (GLsizei row = 0; row < h; row++) {
        int sy = y + row;
        if (sy < 0 || (uint32_t)sy >= st->height || x < 0 || (uint32_t)x >= st->width) continue;
        size_t copy_w = ((uint32_t)(x + w) <= st->width) ? (size_t)w : (size_t)(st->width - (uint32_t)x);
        memcpy((uint8_t *)px + (size_t)row * (size_t)w * 4U, buf + ((size_t)sy * st->width + (size_t)x) * 4U, copy_w * 4U);
    }
    free(buf);
}

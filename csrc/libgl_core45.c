/* libgl_core45.c - OpenGL 4.3-4.5 Compute, SSBO, Persistent GTT, Queries, Sync & RGTC */
#include "libgl_core33.h"

#include <stdlib.h>
#include <string.h>

static uint32_t _tgt_buf(fgl_core_t *k, GLenum tgt) {
    if (tgt == GL_ELEMENT_ARRAY_BUFFER) return k->bound_ebo;
    if (tgt == GL_UNIFORM_BUFFER) return k->bound_ubo;
    if (tgt == GL_SHADER_STORAGE_BUFFER) return k->bound_ssbo;
    if (tgt == GL_DRAW_INDIRECT_BUFFER || tgt == GL_DISPATCH_INDIRECT_BUFFER) return k->bound_indir;
    return k->bound_vbo;
}

void glBufferStorage(GLenum tgt, GLsizeiptr sz, const void *data, GLbitfield flags) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || sz <= 0) return;
    uint32_t id = _tgt_buf(k, tgt); if (!id || id >= FGL_MAX_BUFS) return;
    fgl_buf_t *b = &k->bufs[id];
    if (b->is_gtt) { fermi_gtt_free(c->gpu, &b->gtt); b->is_gtt = 0; b->cpu = NULL; b->va = 0; }
    else if (b->va) { fermi_free(c->gpu, b->va); free(b->cpu); b->cpu = NULL; b->va = 0; }
    size_t asz = ((size_t)sz + 4095U) & ~4095U;
    if ((flags & (GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT)) && fermi_gtt_alloc(c->gpu, asz, &b->gtt) == 0) {
        b->is_gtt = 1; b->va = b->gtt.gpu_va; b->cpu = (uint8_t *)b->gtt.cpu_ptr; b->size = (size_t)sz;
        if (data) memcpy(b->cpu, data, (size_t)sz);
        return;
    }
    glBufferData(tgt, sz, data, GL_DYNAMIC_DRAW);
}

void *glMapBufferRange(GLenum tgt, GLintptr off, GLsizeiptr len, GLbitfield access) {
    (void)len; (void)access; fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k) return NULL;
    uint32_t id = _tgt_buf(k, tgt);
    if (!id || id >= FGL_MAX_BUFS || !k->bufs[id].cpu) return NULL;
    return k->bufs[id].cpu + off;
}
void *glMapBuffer(GLenum tgt, GLenum access) { (void)access; return glMapBufferRange(tgt, 0, 0, GL_MAP_READ_BIT | GL_MAP_WRITE_BIT); }
GLboolean glUnmapBuffer(GLenum tgt) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k) return GL_FALSE;
    uint32_t id = _tgt_buf(k, tgt); if (!id || id >= FGL_MAX_BUFS) return GL_FALSE;
    fgl_buf_t *b = &k->bufs[id];
    if (!b->is_gtt && b->va && b->cpu) fermi_write(c->gpu, b->va, b->cpu, b->size);
    return GL_TRUE;
}

void glBindBuffersBase(GLenum tgt, GLuint first, GLsizei cnt, const GLuint *bufs) {
    for (GLsizei i = 0; bufs && i < cnt; i++) glBindBufferBase(tgt, first + (GLuint)i, bufs[i]);
}

void glDispatchCompute(GLuint gx, GLuint gy, GLuint gz) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || !k->cur_prog || k->cur_prog >= FGL_MAX_PROGS) return;
    fgl_prog_t *pr = &k->progs[k->cur_prog];
    if (!pr->linked || !pr->is_comp) return;
    uint32_t cb[64]; memset(cb, 0, sizeof(cb));
    for (int i = 0; i < 8; i++) memcpy(&cb[i * 2], &k->ssbo_va[i], 8);
    uint32_t lx = pr->cs.local_x ? pr->cs.local_x : 64U;
    uint32_t ly = pr->cs.local_y ? pr->cs.local_y : 1U, lz = pr->cs.local_z ? pr->cs.local_z : 1U;
    cb[16] = gx * lx * gy * ly * gz * lz;
    if (pr->vp_cb_words > 17U) memcpy(&cb[17], &pr->vp_cb0[17], (pr->vp_cb_words - 17U) * 4U);
    else memcpy(&cb[17], &pr->vp_cb0[17], 16U * 4U);
    uint64_t gns = 0;
    fermi_launch(c->gpu, pr->cs_off, gx, gy ? gy : 1U, gz ? gz : 1U, lx, ly, lz,
                 pr->cs.gpr, pr->cs.shared_bytes ? pr->cs.shared_bytes : 256U, cb, sizeof(cb), 0, &gns);
    k->last_gpu_ns += gns;
}

void glDispatchComputeIndirect(GLintptr off) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || !k->bound_indir || !k->bufs[k->bound_indir].cpu) return;
    const uint32_t *g = (const uint32_t *)(k->bufs[k->bound_indir].cpu + off);
    glDispatchCompute(g[0], g[1], g[2]);
}

void glMemoryBarrier(GLbitfield barriers) { (void)barriers; fglx_ctx_t *c = fglx_cur(); if (c) fermi_sync(c->gpu, NULL, NULL); }
void glDrawArraysInstancedBaseInstance(GLenum m, GLint f, GLsizei c, GLsizei inst, GLuint base) { (void)base; glDrawArraysInstanced(m, f, c, inst); }

void glMultiDrawElementsIndirect(GLenum mode, GLenum type, const void *indir, GLsizei cnt, GLsizei stride) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    const uint8_t *base = (k && k->bound_indir && k->bufs[k->bound_indir].cpu)
                        ? k->bufs[k->bound_indir].cpu + (size_t)(uintptr_t)indir : (const uint8_t *)indir;
    if (!base) return;
    size_t st = stride > 0 ? (size_t)stride : 20U;
    for (GLsizei i = 0; i < cnt; i++) {
        const uint32_t *cmd = (const uint32_t *)(base + (size_t)i * st);
        glDrawElementsInstanced(mode, (GLsizei)cmd[0], type, (const void *)(uintptr_t)(cmd[2] * 4U), (GLsizei)(cmd[1] ? cmd[1] : 1U));
    }
}

void glTexStorage2D(GLenum tgt, GLsizei lvls, GLenum ifmt, GLsizei w, GLsizei h) { (void)lvls; glTexImage2D(tgt, 0, (GLint)ifmt, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); }
void glTexStorage3D(GLenum tgt, GLsizei lvls, GLenum ifmt, GLsizei w, GLsizei h, GLsizei d) { (void)tgt; (void)lvls; (void)d; glTexImage2D(GL_TEXTURE_2D, 0, (GLint)ifmt, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); }
void glTexImage3D(GLenum tgt, GLint lvl, GLint ifmt, GLsizei w, GLsizei h, GLsizei d, GLint b, GLenum fmt, GLenum ty, const void *px) { (void)tgt; (void)d; glTexImage2D(GL_TEXTURE_2D, lvl, ifmt, w, h, b, fmt, ty, px); }
void glTexSubImage2D(GLenum tgt, GLint lvl, GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum ty, const void *px) { (void)x; (void)y; glTexImage2D(tgt, lvl, GL_RGBA8, w, h, 0, fmt, ty, px); }
void glTexBuffer(GLenum tgt, GLenum ifmt, GLuint buf) {
    (void)tgt; (void)ifmt; fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || buf == 0 || buf >= FGL_MAX_BUFS || !k->bufs[buf].cpu) return;
    uint32_t px_n = (uint32_t)(k->bufs[buf].size / 4U);
    if (px_n > 0) glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)(px_n > 1024 ? 1024 : px_n), 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, k->bufs[buf].cpu);
}

void glCopyImageSubData(GLuint sn, GLenum st, GLint sl, GLint sx, GLint sy, GLint sz,
                        GLuint dn, GLenum dt, GLint dl, GLint dx, GLint dy, GLint dz,
                        GLsizei w, GLsizei h, GLsizei d) {
    (void)st; (void)sl; (void)sx; (void)sy; (void)sz; (void)dt; (void)dl; (void)dx; (void)dy; (void)dz; (void)d;
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || sn >= FGL_MAX_TEX || dn >= FGL_MAX_TEX) return;
    if (k->texs[sn].bl_va && k->texs[dn].bl_va)
        fermi_dma_copy(c->gpu, k->texs[sn].bl_va, k->texs[dn].bl_va, (size_t)w * (size_t)h * 4U, 0, NULL);
}

void glGenQueries(GLsizei n, GLuint *ids) { for (GLsizei i = 0; i < n; i++) ids[i] = (GLuint)(i + 1); }
void glDeleteQueries(GLsizei n, const GLuint *ids) { (void)n; (void)ids; }
void glBeginQuery(GLenum tgt, GLuint id) {
    (void)tgt; fgl_core_t *k = fgl_core_get(fglx_cur());
    if (k && id < 16U) { k->active_query = id; k->last_gpu_ns = 0; }
}
void glEndQuery(GLenum tgt) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k) return;
    fgl_core_flush(c, 0);
    if (k->active_query && k->active_query < 16U)
        k->query_ns[k->active_query] = (tgt == GL_SAMPLES_PASSED) ? (uint64_t)c->win_w * c->win_h : (k->last_gpu_ns ? k->last_gpu_ns : 10000ULL);
    k->active_query = 0;
}
void glQueryCounter(GLuint id, GLenum tgt) { (void)tgt; fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && id < 16U) k->query_ns[id] = k->last_gpu_ns + 1000ULL; }
void glGetQueryObjectui64v(GLuint id, GLenum p, GLuint64 *v) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!v) return;
    if (p == GL_QUERY_RESULT_AVAILABLE) *v = 1ULL; else *v = (k && id < 16U) ? k->query_ns[id] : 0ULL;
}
void glGetQueryObjectuiv(GLuint id, GLenum p, GLuint *v) { GLuint64 t = 0; glGetQueryObjectui64v(id, p, &t); if (v) *v = (GLuint)t; }

GLsync glFenceSync(GLenum cond, GLbitfield fl) { (void)cond; (void)fl; fglx_flush_frame(fglx_cur()); return (GLsync)(uintptr_t)0xF54C0001ULL; }
GLenum glClientWaitSync(GLsync s, GLbitfield fl, GLuint64 tmo) {
    (void)s; (void)fl; (void)tmo; fglx_ctx_t *c = fglx_cur();
    if (c) fermi_sync(c->gpu, NULL, NULL);
    return GL_ALREADY_SIGNALED;
}
void glWaitSync(GLsync s, GLbitfield fl, GLuint64 tmo) { (void)glClientWaitSync(s, fl, tmo); }
void glDeleteSync(GLsync s) { (void)s; }
void glDebugMessageCallback(GLDEBUGPROC cb, const void *u) { (void)cb; (void)u; }
void glDebugMessageControl(GLenum s, GLenum t, GLenum sv, GLsizei c, const GLuint *ids, GLboolean en) {
    (void)s; (void)t; (void)sv; (void)c; (void)ids; (void)en;
}

/* Decode BC4 (RGTC1) / BC5 (RGTC2 normal map) 4x4 blocks into RGBA8 -> GF108M TIC */
static void _dec_bc4_chan(const uint8_t blk[8], uint8_t out[16]) {
    uint8_t pal[8] = { blk[0], blk[1] };
    for (int i = 0; i < 6; i++) pal[2 + i] = (uint8_t)(((6 - i) * pal[0] + (1 + i) * pal[1]) / 7);
    uint64_t bits = 0; for (int i = 0; i < 6; i++) bits |= ((uint64_t)blk[2 + i]) << (i * 8);
    for (int p = 0; p < 16; p++) out[p] = pal[(bits >> (p * 3)) & 7U];
}
void fgl_upload_rgtc(fglx_ctx_t *c, fgl_tex_t *t, uint32_t ifmt, uint32_t w, uint32_t h, const uint8_t *blk) {
    int is_bc5 = (ifmt == 0x8DBDU || ifmt == 0x8DBEU);
    uint8_t *rgba = (uint8_t *)malloc((size_t)w * h * 4U); if (!rgba) return;
    uint32_t bw = (w + 3U) / 4U, bh = (h + 3U) / 4U, bsz = is_bc5 ? 16U : 8U;
    for (uint32_t by = 0; by < bh; by++) for (uint32_t bx = 0; bx < bw; bx++) {
        const uint8_t *b = blk + ((size_t)by * bw + bx) * bsz;
        uint8_t ch0[16], ch1[16]; _dec_bc4_chan(b, ch0);
        if (is_bc5) _dec_bc4_chan(b + 8, ch1); else memset(ch1, 128, 16);
        for (uint32_t py = 0; py < 4 && by * 4 + py < h; py++)
            for (uint32_t px = 0; px < 4 && bx * 4 + px < w; px++) {
                uint8_t *d = rgba + (((size_t)(by * 4 + py) * w) + (bx * 4 + px)) * 4U;
                d[0] = ch0[py * 4 + px]; d[1] = ch1[py * 4 + px]; d[2] = 255U; d[3] = 255U;
            }
    }
    free(t->l0_rgba); t->l0_rgba = rgba; t->w = w; t->h = h;
    fermi_3d_upload_tex(c->gpu, &c->st3d, w, h, rgba, t->linear, &t->tic_slot); t->has_tic = 1;
}
void fgl_upload_px(fglx_ctx_t *c, fgl_tex_t *t, uint32_t w, uint32_t h, GLenum fmt, GLenum ty, const void *px) {
    size_t n = (size_t)w * (size_t)h; uint8_t *rgba = (uint8_t *)malloc(n * 4U); if (!rgba) return;
    if (ty == GL_FLOAT) {
        const float *f = (const float *)px;
        int nc = (fmt == GL_RED) ? 1 : (fmt == GL_RG ? 2 : (fmt == GL_RGB ? 3 : 4));
        for (size_t i = 0; i < n; i++) for (int ch = 0; ch < 4; ch++) {
            float v = (ch < nc) ? f[i * (size_t)nc + (size_t)ch] : (ch == 3 ? 1.0f : 0.0f);
            v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); rgba[i * 4U + (size_t)ch] = (uint8_t)(v * 255.0f + 0.5f);
        }
    } else if (fmt == GL_RGBA || fmt == 0x80E1U) memcpy(rgba, px, n * 4U);
    else {
        const uint8_t *s = (const uint8_t *)px; int nc = (fmt == GL_RED) ? 1 : (fmt == GL_RG ? 2 : 3);
        for (size_t i = 0; i < n; i++) { rgba[i*4]=s[i*nc]; rgba[i*4+1]=nc>1?s[i*nc+1]:s[i*nc]; rgba[i*4+2]=nc>2?s[i*nc+2]:0; rgba[i*4+3]=255; }
    }
    free(t->l0_rgba); t->l0_rgba = rgba;
    fermi_3d_upload_tex(c->gpu, &c->st3d, w, h, rgba, t->linear, &t->tic_slot); t->has_tic = 1;
}

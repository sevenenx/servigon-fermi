/* libgl_core33.c - OpenGL 3.3/4.2 Core VAOs, VBOs, Instancing, Stencil & 0x9197 Draw Engine */
#include "libgl_core33.h"

#include <stdlib.h>
#include <string.h>

fgl_core_t *fgl_core_get(fglx_ctx_t *c) {
    if (!c) return NULL;
    if (!c->core) {
        c->core = (fgl_core_t *)calloc(1, sizeof(fgl_core_t));
        if (c->core) {
            c->core->depth_func = 0x201U;
            c->core->stencil_func = 0x207U; c->core->stencil_mask = 0xFFU; c->core->stencil_wmask = 0xFFU;
            c->core->stencil_fail = c->core->stencil_zfail = c->core->stencil_zpass = 0x1E00U;
        }
    }
    return c->core;
}

void fgl_core_destroy(fglx_ctx_t *c) {
    if (!c || !c->core) return;
    fgl_core_t *k = c->core;
    for (int i = 1; i < FGL_MAX_BUFS; i++) {
        if (k->bufs[i].is_gtt) fermi_gtt_free(c->gpu, &k->bufs[i].gtt);
        else { if (k->bufs[i].va) fermi_free(c->gpu, k->bufs[i].va); free(k->bufs[i].cpu); }
    }
    for (int i = 1; i < FGL_MAX_SH; i++) free(k->sh[i].src);
    for (int i = 1; i < FGL_MAX_TEX; i++) { free(k->texs[i].l0_rgba); for (int f = 0; f < 6; f++) free(k->texs[i].cube_faces[f]); }
    free(k); c->core = NULL;
}

void glGenBuffers(GLsizei n, GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) { ids[i] = 0; for (GLuint j = 1; j < FGL_MAX_BUFS; j++) if (!k->bufs[j].used) { memset(&k->bufs[j], 0, sizeof(k->bufs[j])); k->bufs[j].used = 1; ids[i] = j; break; } }
}
void glDeleteBuffers(GLsizei n, const GLuint *ids) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) if (ids[i] > 0 && ids[i] < FGL_MAX_BUFS) {
        if (k->bufs[ids[i]].is_gtt) fermi_gtt_free(c->gpu, &k->bufs[ids[i]].gtt);
        else { if (k->bufs[ids[i]].va) fermi_free(c->gpu, k->bufs[ids[i]].va); free(k->bufs[ids[i]].cpu); }
        memset(&k->bufs[ids[i]], 0, sizeof(k->bufs[ids[i]]));
    }
}
void glBindBuffer(GLenum tgt, GLuint id) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || id >= FGL_MAX_BUFS) return;
    if (tgt == GL_ARRAY_BUFFER) k->bound_vbo = id;
    else if (tgt == GL_ELEMENT_ARRAY_BUFFER) { k->bound_ebo = id; if (k->bound_vao) k->vaos[k->bound_vao].ebo = id; }
    else if (tgt == GL_UNIFORM_BUFFER) k->bound_ubo = id;
    else if (tgt == GL_SHADER_STORAGE_BUFFER) k->bound_ssbo = id;
    else if (tgt == GL_DRAW_INDIRECT_BUFFER || tgt == GL_DISPATCH_INDIRECT_BUFFER) k->bound_indir = id;
}
void glBufferData(GLenum tgt, GLsizeiptr sz, const void *data, GLenum usage) {
    (void)usage; fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k || sz <= 0) return;
    uint32_t id = (tgt == GL_ELEMENT_ARRAY_BUFFER) ? k->bound_ebo : (tgt == GL_UNIFORM_BUFFER ? k->bound_ubo :
                  (tgt == GL_SHADER_STORAGE_BUFFER ? k->bound_ssbo : (tgt == GL_DRAW_INDIRECT_BUFFER ? k->bound_indir : k->bound_vbo)));
    if (!id || id >= FGL_MAX_BUFS) return;
    fgl_buf_t *b = &k->bufs[id];
    if (b->is_gtt) { fermi_gtt_free(c->gpu, &b->gtt); b->is_gtt = 0; b->cpu = NULL; b->va = 0; }
    else if (b->va) fermi_free(c->gpu, b->va);
    size_t asz = ((size_t)sz + 255U) & ~255U;
    b->va = fermi_alloc(c->gpu, asz, 256, 0); b->size = (size_t)sz;
    free(b->cpu); b->cpu = (uint8_t *)calloc(1, (size_t)sz);
    if (data && b->cpu) { memcpy(b->cpu, data, (size_t)sz); if (b->va) fermi_write(c->gpu, b->va, data, (size_t)sz); }
}
void glBufferSubData(GLenum tgt, GLintptr off, GLsizeiptr sz, const void *data) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k || !data || sz <= 0) return;
    uint32_t id = (tgt == GL_ELEMENT_ARRAY_BUFFER) ? k->bound_ebo : (tgt == GL_UNIFORM_BUFFER ? k->bound_ubo :
                  (tgt == GL_SHADER_STORAGE_BUFFER ? k->bound_ssbo : (tgt == GL_DRAW_INDIRECT_BUFFER ? k->bound_indir : k->bound_vbo)));
    if (!id || id >= FGL_MAX_BUFS) return;
    fgl_buf_t *b = &k->bufs[id];
    if (b->cpu && (size_t)(off + sz) <= b->size) memcpy(b->cpu + off, data, (size_t)sz);
    if (b->va && (size_t)(off + sz) <= b->size) fermi_write(c->gpu, b->va + (uint64_t)off, data, (size_t)sz);
}

void glGenVertexArrays(GLsizei n, GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) { ids[i] = 0; for (GLuint j = 1; j < FGL_MAX_VAOS; j++) if (!k->vaos[j].used) { memset(&k->vaos[j], 0, sizeof(k->vaos[j])); k->vaos[j].used = 1; ids[i] = j; break; } }
}
void glDeleteVertexArrays(GLsizei n, const GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) if (ids[i] > 0 && ids[i] < FGL_MAX_VAOS) memset(&k->vaos[ids[i]], 0, sizeof(k->vaos[ids[i]]));
}
void glBindVertexArray(GLuint id) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && id < FGL_MAX_VAOS) { k->bound_vao = id; if (id) k->bound_ebo = k->vaos[id].ebo; } }
void glEnableVertexAttribArray(GLuint idx) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && idx < 4U) k->vaos[k->bound_vao].a[idx].enabled = 1; }
void glDisableVertexAttribArray(GLuint idx) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && idx < 4U) k->vaos[k->bound_vao].a[idx].enabled = 0; }
void glVertexAttribPointer(GLuint idx, GLint sz, GLenum ty, GLboolean norm, GLsizei stride, const void *ptr) {
    (void)ty; (void)norm; fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || idx >= 4U) return;
    fgl_attr_t *a = &k->vaos[k->bound_vao].a[idx];
    a->buf = k->bound_vbo; a->comps = sz > 4 ? 4 : sz; a->stride = stride ? stride : sz * 4; a->offset = (size_t)(uintptr_t)ptr;
}
void glVertexAttribDivisor(GLuint idx, GLuint div) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && idx < 4U) k->vaos[k->bound_vao].a[idx].divisor = (int)div; }

void glStencilFunc(GLenum f, GLint ref, GLuint m) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) { k->stencil_func = f; k->stencil_ref = (uint32_t)ref; k->stencil_mask = m; }
}
void glStencilOp(GLenum sf, GLenum df, GLenum dp) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) { k->stencil_fail = sf; k->stencil_zfail = df; k->stencil_zpass = dp; }
}
void glStencilMask(GLuint m) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) k->stencil_wmask = m; }
void glClearStencil(GLint s) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) k->clear_stencil = (uint32_t)s & 0xFFU; }
void glBlendEquation(GLenum m) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) { k->blend_eq_rgb = k->blend_eq_a = m; } }
void glBlendEquationSeparate(GLenum r, GLenum a) { fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) { k->blend_eq_rgb = r; k->blend_eq_a = a; } }
void glBlendFuncSeparate(GLenum sr, GLenum dr, GLenum sa, GLenum da) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k) return;
    k->blend_src_rgb = sr; k->blend_dst_rgb = dr; k->blend_src_a = sa; k->blend_dst_a = da;
}

static uint64_t _pack_vao(fglx_ctx_t *c, fgl_core_t *k, uint32_t nv, uint32_t *out_bytes) {
    fgl_vao_t *v = &k->vaos[k->bound_vao];
    if (v->a[0].enabled && v->a[0].stride == 64 && v->a[0].offset == 0 && v->a[0].buf && k->bufs[v->a[0].buf].va) {
        *out_bytes = (uint32_t)k->bufs[v->a[0].buf].size; return k->bufs[v->a[0].buf].va;
    }
    size_t bytes = (size_t)nv * 64U;
    float *pk = (float *)calloc(nv, 64U); if (!pk) return 0;
    for (uint32_t i = 0; i < nv; i++) {
        pk[i*16 + 3] = 1.0f; pk[i*16 + 6] = 1.0f; pk[i*16 + 8] = pk[i*16 + 9] = pk[i*16 + 10] = pk[i*16 + 11] = 1.0f;
        for (int a = 0; a < 4; a++) {
            if (!v->a[a].enabled || !v->a[a].buf || !k->bufs[v->a[a].buf].cpu) continue;
            size_t off = v->a[a].offset + (size_t)i * (size_t)v->a[a].stride;
            if (off + (size_t)v->a[a].comps * 4U <= k->bufs[v->a[a].buf].size)
                memcpy(&pk[i*16 + a*4], k->bufs[v->a[a].buf].cpu + off, (size_t)v->a[a].comps * 4U);
        }
    }
    uint64_t va = fermi_alloc(c->gpu, bytes, 256, 0);
    if (va) { fermi_write(c->gpu, va, pk, bytes); if (k->n_tmp < FGL_MAX_ADV) k->tmp_vbo[k->n_tmp++] = va; }
    free(pk); *out_bytes = (uint32_t)bytes; return va;
}

static void _queue_core_draw(GLenum mode, GLint first, GLsizei cnt, int indexed, GLsizei inst) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || !k->cur_prog || k->cur_prog >= FGL_MAX_PROGS || !k->progs[k->cur_prog].linked || k->n_adv >= FGL_MAX_ADV) return;
    fgl_prog_t *pr = &k->progs[k->cur_prog];
    uint32_t idx = k->n_adv++, vbytes = 0, nv = (uint32_t)(first + cnt);
    if (indexed && k->bound_ebo && k->bufs[k->bound_ebo].cpu) {
        const uint32_t *ib = (const uint32_t *)k->bufs[k->bound_ebo].cpu; nv = 0;
        for (GLsizei i = 0; i < cnt; i++) if (ib[i] + 1U > nv) nv = ib[i] + 1U;
    }
    fermi_adv_draw_t *ad = &k->adv_draws[idx]; memset(ad, 0, sizeof(*ad));
    ad->base.mesh.v_va = _pack_vao(c, k, nv ? nv : 1U, &vbytes); ad->base.mesh.v_bytes = vbytes;
    if (indexed && k->bound_ebo) {
        ad->base.mesh.i_va = k->bufs[k->bound_ebo].va; ad->base.mesh.i_bytes = (uint32_t)k->bufs[k->bound_ebo].size;
        ad->base.mesh.i_count = (uint32_t)cnt;
    } else { ad->base.first_vtx = (uint32_t)first; ad->base.vtx_count = (uint32_t)cnt; }
    ad->base.vp_off = pr->vp_off; ad->base.vp_gpr = pr->vp.gpr;
    ad->base.fp_off = pr->fp_off; ad->base.fp_gpr = pr->fp.gpr;
    memcpy(k->adv_vp_cb[idx], pr->vp_cb0, sizeof(pr->vp_cb0));
    memcpy(k->adv_fp_cb[idx], pr->fp_cb0, sizeof(pr->fp_cb0));
    ad->base.vp_cb0 = k->adv_vp_cb[idx]; ad->base.vp_cb0_words = pr->vp_cb_words;
    ad->base.fp_cb0 = k->adv_fp_cb[idx]; ad->base.fp_cb0_words = pr->fp_cb_words;
    ad->base.flags = c->flags; ad->base.v_stride = 64;
    ad->has_tex_units = 1;
    for (int u = 0; u < 8; u++) {
        int want_cube = 0;
        for (uint32_t s = 0; s < pr->fp.n_unifs; s++)
            if (pr->fp.unifs[s].kind == FSC_VK_SAMP && pr->fp.unifs[s].slot == (uint16_t)u && pr->fp.unifs[s].type == FSC_TY_SAMPCUBE) want_cube = 1;
        uint32_t id = want_cube ? k->bound_cube[u] : k->bound_tex[u];
        ad->tex_units[u] = id ? fgl_tex_ensure_tic(c, &k->texs[id]) : 0xFFFFFFFFU;
    }
    for (int b = 0; b < 4; b++) { ad->vp_ubo_va[b] = ad->fp_ubo_va[b] = k->ubo_va[b]; ad->vp_ubo_sz[b] = ad->fp_ubo_sz[b] = k->ubo_sz[b]; }
    ad->depth_func = k->depth_func; ad->prim_type = (mode == GL_LINES) ? 1U : (mode == GL_TRIANGLE_STRIP ? 5U : 4U);
    ad->instances = (uint32_t)(inst > 1 ? inst : 1);
    c->dirty = 1;
}

void glDrawArrays(GLenum m, GLint f, GLsizei c) { _queue_core_draw(m, f, c, 0, 1); }
void glDrawArraysInstanced(GLenum m, GLint f, GLsizei c, GLsizei i) { _queue_core_draw(m, f, c, 0, i); }
void glDrawElements(GLenum m, GLsizei c, GLenum ty, const void *idx) { (void)ty; (void)idx; _queue_core_draw(m, 0, c, 1, 1); }
void glDrawElementsInstanced(GLenum m, GLsizei c, GLenum ty, const void *idx, GLsizei i) { (void)ty; (void)idx; _queue_core_draw(m, 0, c, 1, i); }

int fgl_core_flush(fglx_ctx_t *c, int detile_default) {
    fgl_core_t *k = c ? c->core : NULL;
    if (!k || (k->n_adv == 0 && !c->clear_mask)) return 0;
    fermi_adv_pass_t p; memset(&p, 0, sizeof(p));
    uint32_t fbo = k->bound_fbo;
    if (fbo && k->fbos[fbo].used) {
        fgl_fbo_t *f = &k->fbos[fbo];
        p.w = f->w ? f->w : c->rt_w; p.h = f->h ? f->h : c->win_h;
        p.n_rt = f->n_draw_bufs; p.msaa4 = f->msaa4;
        if (f->depth_tex && !f->color_tex[0] && !f->color_rbo[0]) {
            p.n_rt = 1; p.rt_va[0] = k->texs[f->depth_tex].bl_va; p.rt_fmt[0] = FERMI_RT_FMT_R32F;
        } else {
            for (uint32_t i = 0; i < p.n_rt; i++) {
                if (f->color_rbo[i]) p.rt_va[i] = k->rbos[f->color_rbo[i]].bl_va;
                else if (f->color_tex[i]) { p.rt_va[i] = k->texs[f->color_tex[i]].bl_va; p.rt_fmt[i] = k->texs[f->color_tex[i]].fmt; }
            }
        }
    } else { p.w = c->rt_w; p.h = c->win_h; p.n_rt = 1; p.rt_va[0] = FERMI_VA_TILED_RT; }
    p.use_z24s8 = k->stencil_en; p.stencil_en = k->stencil_en; p.stencil_func = k->stencil_func;
    p.stencil_ref = k->stencil_ref; p.stencil_mask = k->stencil_mask; p.stencil_wmask = k->stencil_wmask;
    p.stencil_fail = k->stencil_fail; p.stencil_zfail = k->stencil_zfail; p.stencil_zpass = k->stencil_zpass;
    memcpy(p.clear_rgba, c->clear_col, 16); p.clear_mask = (uint32_t)c->clear_mask; p.clear_stencil = k->clear_stencil;
    uint64_t gns = 0;
    int rc = fermi_adv_render(c->gpu, &c->st3d, &p, k->adv_draws, k->n_adv, &gns);
    k->last_gpu_ns += gns;
    if (rc == 0 && fbo == 0 && detile_default) fermi_adv_detile_rt(c->gpu, p.rt_va[0], c->st3d.fb_va, p.w, p.h, 4, 0);
    for (uint32_t i = 0; i < k->n_tmp; i++) fermi_free(c->gpu, k->tmp_vbo[i]);
    k->n_tmp = 0; k->n_adv = 0; c->clear_mask = 0; c->dirty = 0;
    return rc;
}

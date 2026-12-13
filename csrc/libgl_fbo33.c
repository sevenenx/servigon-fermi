/* libgl_fbo33.c - OpenGL 3.3/4.2 Textures (2D/Cube/Mip/DXT1-5/Shadow) & MRT/MSAA FBOs */
#include "libgl_core33.h"

#include <stdlib.h>
#include <string.h>

void glGenTextures(GLsizei n, GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) { ids[i] = 0; for (GLuint j = 1; j < FGL_MAX_TEX; j++) if (!k->texs[j].used) { memset(&k->texs[j], 0, sizeof(k->texs[j])); k->texs[j].used = k->texs[j].linear = 1; ids[i] = j; break; } }
}
void glDeleteTextures(GLsizei n, const GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) if (ids[i] > 0 && ids[i] < FGL_MAX_TEX) {
        free(k->texs[ids[i]].l0_rgba); for (int f = 0; f < 6; f++) free(k->texs[ids[i]].cube_faces[f]);
        memset(&k->texs[ids[i]], 0, sizeof(k->texs[ids[i]]));
    }
}
void glActiveTexture(GLenum tex) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (k && tex >= GL_TEXTURE0 && tex < GL_TEXTURE0 + 8) k->active_unit = tex - GL_TEXTURE0;
}
void glBindTexture(GLenum target, GLuint id) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || id >= FGL_MAX_TEX) return;
    if (target == GL_TEXTURE_CUBE_MAP) k->bound_cube[k->active_unit] = id;
    else k->bound_tex[k->active_unit] = id;
    if (id && !k->texs[id].target) k->texs[id].target = target;
}
void glTexParameteri(GLenum target, GLenum pname, GLint param) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k) return;
    uint32_t id = (target == GL_TEXTURE_CUBE_MAP) ? k->bound_cube[k->active_unit] : k->bound_tex[k->active_unit];
    if (!id || id >= FGL_MAX_TEX) return;
    fgl_tex_t *t = &k->texs[id];
    if (pname == GL_TEXTURE_MIN_FILTER || pname == GL_TEXTURE_MAG_FILTER) t->linear = (param != GL_NEAREST);
    if (pname == GL_TEXTURE_COMPARE_MODE && param == GL_COMPARE_REF_TO_TEXTURE) { t->is_shadow = 1; t->has_tic = 0; }
}

void glTexImage2D(GLenum target, GLint lvl, GLint ifmt, GLsizei w, GLsizei h,
                  GLint border, GLenum fmt, GLenum type, const void *px) {
    (void)border; (void)type;
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || lvl != 0 || w <= 0 || h <= 0) return;
    int is_cf = (target >= GL_TEXTURE_CUBE_MAP_POSITIVE_X && target <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);
    uint32_t id = is_cf ? k->bound_cube[k->active_unit] : k->bound_tex[k->active_unit];
    if (!id || id >= FGL_MAX_TEX) return;
    fgl_tex_t *t = &k->texs[id]; t->w = (uint32_t)w; t->h = (uint32_t)h;
    if (is_cf) {
        int f = (int)(target - GL_TEXTURE_CUBE_MAP_POSITIVE_X);
        size_t sz = (size_t)w * (size_t)h * 4U;
        free(t->cube_faces[f]); t->cube_faces[f] = (uint8_t *)malloc(sz);
        if (t->cube_faces[f] && px) memcpy(t->cube_faces[f], px, sz);
        t->cube_mask |= (1U << (uint32_t)f); t->target = GL_TEXTURE_CUBE_MAP;
        if (t->cube_mask == 0x3FU) {
            const void *ptrs[6]; for (int i = 0; i < 6; i++) ptrs[i] = t->cube_faces[i];
            fermi_adv_tex_t at;
            if (fermi_tex_upload_cube(c->gpu, &c->st3d, (uint32_t)w, ptrs, &at) == 0) {
                t->tic_slot = at.tic_slot; t->bl_va = at.bl_va; t->tile_mode = at.tile_mode; t->has_tic = 1;
            }
        }
        return;
    }
    t->target = GL_TEXTURE_2D;
    if (ifmt == GL_DEPTH_COMPONENT || ifmt == GL_DEPTH_COMPONENT24 || ifmt == GL_DEPTH_COMPONENT32F || ifmt == GL_R32F || fmt == GL_DEPTH_COMPONENT) {
        t->is_depth = 1; t->fmt = FERMI_RT_FMT_R32F;
        t->tile_mode = fermi_adv_tile_mode((uint32_t)h);
        t->bl_va = fermi_bl_alloc((size_t)((w*4U+63U)&~63U) * (size_t)((h+127U)&~127U));
        t->has_tic = 0;
        return;
    }
    t->fmt = FERMI_RT_FMT_RGBA8;
    if (!px) {
        t->tile_mode = fermi_adv_tile_mode((uint32_t)h);
        t->bl_va = fermi_bl_alloc((size_t)((w*4U+63U)&~63U) * (size_t)((h+127U)&~127U));
        t->has_tic = 0;
        return;
    }
    fgl_upload_px(c, t, (uint32_t)w, (uint32_t)h, fmt, type, px);
}

void glCompressedTexImage2D(GLenum target, GLint lvl, GLenum ifmt, GLsizei w, GLsizei h,
                            GLint border, GLsizei img_sz, const void *data) {
    (void)target; (void)lvl; (void)border;
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || !data || w <= 0 || h <= 0) return;
    uint32_t id = k->bound_tex[k->active_unit]; if (!id || id >= FGL_MAX_TEX) return;
    fgl_tex_t *t = &k->texs[id];
    if (ifmt == 0x8DBBU || ifmt == 0x8DBCU || ifmt == 0x8DBDU || ifmt == 0x8DBEU) {
        fgl_upload_rgtc(c, t, ifmt, (uint32_t)w, (uint32_t)h, (const uint8_t *)data);
        return;
    }
    uint32_t dfmt = (ifmt == 0x83F3U) ? FERMI_TEX_DXT5 : FERMI_TEX_DXT1;
    fermi_adv_tex_t at;
    if (fermi_tex_upload_dxt(c->gpu, &c->st3d, (uint32_t)w, (uint32_t)h, dfmt, data, (size_t)img_sz, t->linear, &at) == 0) {
        t->w = (uint32_t)w; t->h = (uint32_t)h; t->tic_slot = at.tic_slot; t->bl_va = at.bl_va; t->has_tic = 1;
    }
}

void glGenerateMipmap(GLenum target) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || target != GL_TEXTURE_2D) return;
    uint32_t id = k->bound_tex[k->active_unit];
    if (!id || id >= FGL_MAX_TEX || !k->texs[id].l0_rgba) return;
    fgl_tex_t *t = &k->texs[id]; fermi_adv_tex_t at;
    if (fermi_tex_upload_mips(c->gpu, &c->st3d, t->w, t->h, t->l0_rgba, 8, &at) == 0) {
        t->tic_slot = at.tic_slot; t->bl_va = at.bl_va; t->tile_mode = at.tile_mode; t->has_tic = 1;
    }
}

uint32_t fgl_tex_ensure_tic(fglx_ctx_t *c, fgl_tex_t *t) {
    if (!t || !t->used) return c->default_tex;
    if (!t->has_tic && t->bl_va) {
        fermi_tex_create_rt_view(c->gpu, &c->st3d, t->bl_va, t->w, t->h, t->tile_mode,
                                 t->is_depth, t->is_shadow, t->linear, &t->tic_slot);
        t->has_tic = 1;
    }
    return t->has_tic ? t->tic_slot : c->default_tex;
}

void glGenFramebuffers(GLsizei n, GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) { ids[i] = 0; for (GLuint j = 1; j < FGL_MAX_FBOS; j++) if (!k->fbos[j].used) { memset(&k->fbos[j], 0, sizeof(k->fbos[j])); k->fbos[j].used = k->fbos[j].n_draw_bufs = 1; ids[i] = j; break; } }
}
void glDeleteFramebuffers(GLsizei n, const GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) if (ids[i] > 0 && ids[i] < FGL_MAX_FBOS) memset(&k->fbos[ids[i]], 0, sizeof(k->fbos[ids[i]]));
}
void glBindFramebuffer(GLenum target, GLuint id) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k || id >= FGL_MAX_FBOS) return;
    if (target == GL_READ_FRAMEBUFFER) { k->bound_read_fbo = id; return; }
    if (k->bound_fbo != id && k->n_adv > 0) fgl_core_flush(c, 0);
    k->bound_fbo = id;
    if (target == GL_FRAMEBUFFER) k->bound_read_fbo = id;
}
void glFramebufferTexture2D(GLenum target, GLenum att, GLenum textgt, GLuint tid, GLint lvl) {
    (void)target; (void)textgt; (void)lvl;
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || !k->bound_fbo || tid >= FGL_MAX_TEX) return;
    fgl_fbo_t *f = &k->fbos[k->bound_fbo];
    if (att >= GL_COLOR_ATTACHMENT0 && att < GL_COLOR_ATTACHMENT0 + 4) {
        f->color_tex[att - GL_COLOR_ATTACHMENT0] = tid;
        if (tid) { f->w = k->texs[tid].w; f->h = k->texs[tid].h; }
    } else if (att == GL_DEPTH_ATTACHMENT || att == GL_DEPTH_STENCIL_ATTACHMENT) {
        f->depth_tex = tid;
        if (tid && !f->w) { f->w = k->texs[tid].w; f->h = k->texs[tid].h; }
    }
}
void glDrawBuffers(GLsizei n, const GLenum *bufs) {
    (void)bufs; fgl_core_t *k = fgl_core_get(fglx_cur());
    if (k && k->bound_fbo) k->fbos[k->bound_fbo].n_draw_bufs = (uint32_t)(n > 4 ? 4 : (n < 1 ? 1 : n));
}
GLenum glCheckFramebufferStatus(GLenum target) { (void)target; return GL_FRAMEBUFFER_COMPLETE; }

void glGenRenderbuffers(GLsizei n, GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) { ids[i] = 0; for (GLuint j = 1; j < FGL_MAX_RBOS; j++) if (!k->rbos[j].used) { memset(&k->rbos[j], 0, sizeof(k->rbos[j])); k->rbos[j].used = 1; ids[i] = j; break; } }
}
void glDeleteRenderbuffers(GLsizei n, const GLuint *ids) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k || !ids) return;
    for (GLsizei i = 0; i < n; i++) if (ids[i] > 0 && ids[i] < FGL_MAX_RBOS) memset(&k->rbos[ids[i]], 0, sizeof(k->rbos[ids[i]]));
}
void glBindRenderbuffer(GLenum tgt, GLuint id) { (void)tgt; fgl_core_t *k = fgl_core_get(fglx_cur()); if (k && id < FGL_MAX_RBOS) k->bound_rbo = id; }
void glRenderbufferStorageMultisample(GLenum tgt, GLsizei samples, GLenum ifmt, GLsizei w, GLsizei h) {
    (void)tgt; fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || !k->bound_rbo || w <= 0 || h <= 0) return;
    fgl_rbo_t *r = &k->rbos[k->bound_rbo]; r->w = (uint32_t)w; r->h = (uint32_t)h; r->fmt = ifmt; r->samples = (samples >= 4) ? 4U : 1U;
    if (ifmt != GL_DEPTH_COMPONENT24 && ifmt != GL_DEPTH24_STENCIL8 && ifmt != GL_DEPTH_COMPONENT) {
        uint32_t sw = r->samples == 4U ? (uint32_t)w * 2U : (uint32_t)w, sh = r->samples == 4U ? (uint32_t)h * 2U : (uint32_t)h;
        r->bl_va = fermi_bl_alloc((size_t)((sw*4U+63U)&~63U) * (size_t)((sh+127U)&~127U));
    }
}
void glRenderbufferStorage(GLenum tgt, GLenum ifmt, GLsizei w, GLsizei h) { glRenderbufferStorageMultisample(tgt, 1, ifmt, w, h); }
void glFramebufferRenderbuffer(GLenum tgt, GLenum att, GLenum rbtgt, GLuint rid) {
    (void)tgt; (void)rbtgt; fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || !k->bound_fbo || rid >= FGL_MAX_RBOS) return;
    fgl_fbo_t *f = &k->fbos[k->bound_fbo];
    if (att >= GL_COLOR_ATTACHMENT0 && att < GL_COLOR_ATTACHMENT0 + 4) {
        f->color_rbo[att - GL_COLOR_ATTACHMENT0] = rid;
        if (rid) { f->w = k->rbos[rid].w; f->h = k->rbos[rid].h; f->msaa4 = (k->rbos[rid].samples == 4U); }
    } else if (att == GL_DEPTH_ATTACHMENT || att == GL_DEPTH_STENCIL_ATTACHMENT) f->depth_rbo = rid;
}
void glBlitFramebuffer(GLint sx0, GLint sy0, GLint sx1, GLint sy1, GLint dx0, GLint dy0, GLint dx1, GLint dy1, GLbitfield mask, GLenum filt) {
    (void)sx0; (void)sy0; (void)sx1; (void)sy1; (void)dx0; (void)dy0; (void)dx1; (void)dy1; (void)mask; (void)filt;
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c); if (!k) return;
    fgl_core_flush(c, 0);
    uint32_t rf = k->bound_read_fbo, df = k->bound_fbo;
    if (!rf) return;
    uint64_t dst_va = FERMI_VA_TILED_RT; uint32_t dw = c->rt_w, dh = c->win_h;
    if (df && k->fbos[df].color_tex[0]) { dst_va = k->texs[k->fbos[df].color_tex[0]].bl_va; dw = k->fbos[df].w; dh = k->fbos[df].h; }
    if (k->fbos[rf].msaa4 && k->fbos[rf].color_rbo[0] && k->rbos[k->fbos[rf].color_rbo[0]].bl_va) {
        fermi_adv_resolve_msaa4(c->gpu, &c->st3d, k->rbos[k->fbos[rf].color_rbo[0]].bl_va, dst_va, dw, dh);
    } else if (k->fbos[rf].color_tex[0] && k->texs[k->fbos[rf].color_tex[0]].bl_va) {
        fermi_dma_copy(c->gpu, k->texs[k->fbos[rf].color_tex[0]].bl_va, dst_va, (size_t)((dw*4U+63U)&~63U)*((dh+127U)&~127U), 0, NULL);
    } else return;
    if (df == 0) fermi_adv_detile_rt(c->gpu, dst_va, c->st3d.fb_va, dw, dh, 4, 0);
}

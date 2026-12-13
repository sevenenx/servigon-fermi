/* libgl_core33.h - OpenGL 3.3 / 4.2 Core Profile Internal State for libGL.so.1 */
#ifndef LIBGL_CORE33_H
#define LIBGL_CORE33_H

#include "libgl_internal.h"
#include "fermi_adv.h"
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>

#define FGL_MAX_BUFS  64
#define FGL_MAX_VAOS  32
#define FGL_MAX_SH    32
#define FGL_MAX_PROGS 16
#define FGL_MAX_TEX   64
#define FGL_MAX_FBOS  16
#define FGL_MAX_RBOS  16
#define FGL_MAX_ADV   64

typedef struct {
    uint64_t        va;
    uint8_t        *cpu;
    size_t          size;
    fermi_gtt_buf_t gtt;
    int             is_gtt, used;
} fgl_buf_t;

typedef struct {
    uint32_t buf;
    int      comps, stride, enabled, divisor;
    size_t   offset;
} fgl_attr_t;

typedef struct {
    fgl_attr_t a[4];
    uint32_t   ebo;
    int        used;
} fgl_vao_t;

typedef struct {
    uint32_t type;
    char    *src;
    int      compiled, used;
} fgl_sh_t;

typedef struct {
    uint32_t   vs_id, fs_id, cs_id;
    fsc_prog_t vp, fp, cs;
    uint32_t   vp_off, fp_off, cs_off;
    uint32_t   vp_cb0[64], fp_cb0[64];
    uint32_t   vp_cb_words, fp_cb_words;
    int        linked, is_comp, used;
} fgl_prog_t;

typedef struct {
    uint32_t target, w, h, tic_slot, tile_mode, fmt;
    uint64_t bl_va;
    uint8_t *l0_rgba;
    uint8_t *cube_faces[6];
    uint32_t cube_mask;
    int      linear, is_depth, is_shadow, has_tic, used;
} fgl_tex_t;

typedef struct {
    uint32_t w, h, samples, fmt;
    uint64_t bl_va;
    int      used;
} fgl_rbo_t;

typedef struct {
    uint32_t color_tex[4];
    uint32_t color_rbo[4];
    uint32_t depth_tex, depth_rbo;
    uint32_t n_draw_bufs;
    uint32_t w, h, msaa4;
    int      used;
} fgl_fbo_t;

typedef struct fgl_core {
    fgl_buf_t  bufs[FGL_MAX_BUFS];
    fgl_vao_t  vaos[FGL_MAX_VAOS];
    fgl_sh_t   sh[FGL_MAX_SH];
    fgl_prog_t progs[FGL_MAX_PROGS];
    fgl_tex_t  texs[FGL_MAX_TEX];
    fgl_rbo_t  rbos[FGL_MAX_RBOS];
    fgl_fbo_t  fbos[FGL_MAX_FBOS];
    uint32_t   bound_vbo, bound_ebo, bound_ubo, bound_ssbo, bound_indir, bound_vao, cur_prog;
    uint32_t   active_unit, bound_tex[8], bound_cube[8];
    uint32_t   bound_fbo, bound_read_fbo, bound_rbo;
    uint64_t   ubo_va[4], ssbo_va[8];
    uint32_t   ubo_sz[4], ssbo_sz[8];
    uint64_t   last_gpu_ns, query_ns[16];
    uint32_t   active_query;
    /* Raster / Stencil / Blend state */
    uint32_t   depth_func;
    uint32_t   stencil_en, stencil_func, stencil_ref, stencil_mask, stencil_wmask;
    uint32_t   stencil_fail, stencil_zfail, stencil_zpass, clear_stencil;
    uint32_t   blend_eq_rgb, blend_src_rgb, blend_dst_rgb;
    uint32_t   blend_eq_a, blend_src_a, blend_dst_a;
    uint32_t   vp_w, vp_h;
    /* Queued Core 3.3 draws for current FBO */
    fermi_adv_draw_t adv_draws[FGL_MAX_ADV];
    uint32_t         adv_vp_cb[FGL_MAX_ADV][64];
    uint32_t         adv_fp_cb[FGL_MAX_ADV][64];
    uint32_t         n_adv;
    uint64_t         tmp_vbo[FGL_MAX_ADV];
    uint32_t         n_tmp;
} fgl_core_t;

fgl_core_t *fgl_core_get(fglx_ctx_t *c);
void        fgl_core_destroy(fglx_ctx_t *c);
int         fgl_core_flush(fglx_ctx_t *c, int detile_default);
uint32_t    fgl_tex_ensure_tic(fglx_ctx_t *c, fgl_tex_t *t);
void        fgl_upload_rgtc(fglx_ctx_t *c, fgl_tex_t *t, uint32_t ifmt, uint32_t w, uint32_t h, const uint8_t *blk);
void        fgl_upload_px(fglx_ctx_t *c, fgl_tex_t *t, uint32_t w, uint32_t h, GLenum fmt, GLenum type, const void *px);

#endif

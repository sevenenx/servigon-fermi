/* gles_fermi_internal.h - Shared Context for Drop-in libEGL.so.1 & libGLESv2.so.2 */
#ifndef GLES_FERMI_INTERNAL_H
#define GLES_FERMI_INTERNAL_H

#include "fermi.h"
#include "fermi_sc.h"

#define FGL_MAX_OBJS   64
#define FGL_MAX_SHDRS  32
#define FGL_MAX_PROGS  16
#define FGL_MAX_FBOS   16
#define FGL_MAX_DRAWS  64

typedef struct {
    uint64_t gpu_va;
    size_t   size;
    uint8_t *cpu_data;
} fgl_buf_t;

typedef struct {
    uint32_t tex_slot;
    uint32_t width, height;
    int      valid;
} fgl_tex_t;

typedef struct {
    uint32_t         tex_id;
    uint32_t         width, height;
    fermi_3d_state_t st3d;
    int              ready;
    int              dirty;
} fgl_fbo_t;

typedef struct {
    uint32_t    type;
    char       *src;
    fsc_prog_t *prog;
    int         compiled;
} fgl_shader_t;

typedef struct {
    char    name[32];
    int16_t vp_off, fp_off;
    uint8_t type;
} fgl_unif_t;

typedef struct {
    uint32_t    vs_id, fs_id;
    uint32_t    vp_off, vp_gpr, fp_off, fp_gpr;
    int         linked, use_custom;
    fsc_prog_t *vp, *fp;
    fgl_unif_t  unifs[32];
    uint32_t    n_unifs;
    uint32_t    vp_cb0[64];
    uint32_t    fp_cb0[64];
    char        attr_bind[8][32];
} fgl_prog_t;

typedef struct {
    int       enabled;
    int       size;
    uint32_t  type;
    int       stride;
    uintptr_t offset;
    uint32_t  vbo;
} fgl_attrib_t;

typedef struct {
    fermi_ctx_t     *gpu;
    fermi_3d_state_t st3d;
    uint32_t         width, height;
    char             shader_dir[256];
    float            clear_col[4];
    int              clear_mask;
    uint32_t         flags;           /* bit0=cull, bit1=blend, bit2=depth_test, bit3=depth_write */
    fgl_buf_t        bufs[FGL_MAX_OBJS];
    fgl_tex_t        texs[FGL_MAX_OBJS];
    fgl_fbo_t        fbos[FGL_MAX_FBOS];
    fgl_shader_t     shdrs[FGL_MAX_SHDRS];
    fgl_prog_t       progs[FGL_MAX_PROGS];
    fgl_attrib_t     attribs[8];
    int              has_attrib_api;
    uint32_t         bound_vbo, bound_ibo, bound_tex, bound_fbo, cur_prog;
    uint32_t         next_buf, next_tex, next_fbo, next_shdr, next_prog;
    /* Legacy G5 fixed-shader uniforms & queue */
    float            u_mvp[16], u_model[16], u_light[3], u_cam[3];
    float            u_ambient, u_diffuse, u_specular, u_tex_weight, u_alpha;
    fermi_3d_obj_t   queue[32];
    uint32_t         n_queue;
    /* Custom GLSL JIT draw queue & scratch VRAM arena */
    fermi_3d_draw_t  cdraws[FGL_MAX_DRAWS];
    uint32_t         ccb_vp[FGL_MAX_DRAWS][64];
    uint32_t         ccb_fp[FGL_MAX_DRAWS][64];
    uint32_t         n_cdraws;
    uint64_t         scratch_vbo_va, scratch_ibo_va;
    size_t           scratch_vbo_pos, scratch_ibo_pos;
    uint32_t         default_tex;
    uint8_t         *read_cache;
    int              dirty;
} fgl_ctx_t;

fgl_ctx_t *fgl_get_current_ctx(void);
void       fgl_set_current_ctx(fgl_ctx_t *ctx);
int        fgl_flush_frame(fgl_ctx_t *ctx);
void       fgl_sync_fbo_to_tex(fgl_ctx_t *c, uint32_t fbo_id);
void       fgl_submit_custom_draw(fgl_ctx_t *c, uint32_t mode, int indexed,
                                  int first, int count, uint32_t idx_type, const void *indices);

#endif

/* libgl_internal.h - Drop-in Desktop OpenGL 2.1 + GLX 1.4 Internal State */
#ifndef LIBGL_INTERNAL_H
#define LIBGL_INTERNAL_H

#include "fermi.h"
#include "fermi_sc.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>

#define FGLX_MAX_LISTS 64
#define FGLX_MAX_DRAWS 64

typedef struct {
    float p[4], n[4], c[4], uv[4];
} fglx_vtx_t;

typedef struct {
    uint64_t gpu_va;
    uint32_t v_bytes;
    uint32_t v_count;
    float    mat_col[4];
    int      has_mat;
    int      valid;
} fglx_list_t;

typedef struct {
    fermi_ctx_t     *gpu;
    fermi_3d_state_t st3d;
    int              st3d_ready;
    uint32_t         win_w, win_h, rt_w;
    char             shader_dir[256];
    /* Live X11 XShm presenter */
    Display         *dpy;
    Window           win;
    GC               xgc;
    XImage          *ximg;
    XShmSegmentInfo  xshm;
    int              use_xshm;
    uint8_t         *raw_buf;
    fermi_prime_t    prime;
    /* Compiled FFP GLSL->sm_21 shaders */
    uint32_t         ffp_vp_off, ffp_vp_gpr;
    uint32_t         ffp_fp_off, ffp_fp_gpr;
    /* OpenGL 1.x/2.1 matrix stacks (column-major!) */
    uint32_t         mat_mode;
    float            mv[32][16];
    float            proj[16][16];
    int              mv_top, proj_top;
    /* Lighting & raster state */
    float            clear_col[4];
    int              clear_mask;
    uint32_t         flags;           /* bit0=cull, bit1=blend, bit2=depth_test, bit3=depth_write */
    int              lighting_on;
    float            light0_pos[4];
    float            mat_col[4];
    float            cur_col[4];
    float            cur_nrm[3];
    float            cur_uv[2];
    /* Immediate mode & display list recorder */
    int              in_begin;
    uint32_t         begin_mode;
    fglx_vtx_t      *rec_v;
    uint32_t         rec_n, rec_cap, prim_start;
    uint32_t         cur_list;
    int              cur_list_exec;
    float            cur_list_mat[4];
    int              cur_list_has_mat;
    fglx_list_t      lists[FGLX_MAX_LISTS];
    uint32_t         next_list;
    /* Draw queue & dynamic VBO arena */
    fermi_3d_draw_t  draws[FGLX_MAX_DRAWS];
    uint32_t         cb_vp[FGLX_MAX_DRAWS][32];
    uint32_t         cb_fp[FGLX_MAX_DRAWS][16];
    uint32_t         n_draws;
    uint64_t         imm_va;
    size_t           imm_pos;
    uint32_t         default_tex;
    int              dirty;
    struct fgl_core *core;
} fglx_ctx_t;

int  fgl_core_flush(fglx_ctx_t *c, int detile_default);
void fgl_core_destroy(fglx_ctx_t *c);

fglx_ctx_t *fglx_cur(void);
void        fglx_cm_ident(float m[16]);
void        fglx_cm_mul(float out[16], const float a[16], const float b[16]);
void        fglx_queue_vbo(fglx_ctx_t *c, uint64_t va, uint32_t vbytes, uint32_t vcnt,
                           const float *mat_override);
int         fglx_flush_frame(fglx_ctx_t *c);

#endif

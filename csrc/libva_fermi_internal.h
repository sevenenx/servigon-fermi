/* libva_fermi_internal.h - Shared Internal State for Open sm_21 VA-API Backend */
#ifndef LIBVA_FERMI_INTERNAL_H
#define LIBVA_FERMI_INTERNAL_H

#include "fermi.h"
#include "va_fermi_abi.h"

#define FVA_MAX_SURF 32
#define FVA_MAX_BUF  32

typedef struct {
    int used, is_gtt; uint32_t w, h, fourcc, stride; size_t size;
    uint64_t gpu_va; uint8_t *cpu; fermi_gtt_buf_t gtt;
} fva_surf_t;

typedef struct {
    int used, type, surf_ref; size_t size; uint8_t *data;
} fva_buf_t;

typedef struct {
    fermi_ctx_t *gpu;
    uint32_t k_nv2rgb, k_rgb2nv, k_idct, k_deint;
    uint64_t cos_va, scratch_va;
    size_t   scratch_sz;
    fva_surf_t surfs[FVA_MAX_SURF];
    fva_buf_t  bufs[FVA_MAX_BUF];
    VASurfaceID cur_target;
} fva_drv_t;

VAStatus fva_mk_buf(VADriverContextP c, VAContextID ctx, int ty, uint32_t sz, uint32_t ne, void *data, VABufferID *out);
VAStatus fva_rm_buf(VADriverContextP c, VABufferID id);
VAStatus fva_map_buf(VADriverContextP c, VABufferID id, void **p);
VAStatus fva_unmap_buf(VADriverContextP c, VABufferID id);
VAStatus fva_beg_pic(VADriverContextP c, VAContextID ctx, VASurfaceID tgt);
VAStatus fva_ren_pic(VADriverContextP c, VAContextID ctx, VABufferID *bs, int nb);
VAStatus fva_end_pic(VADriverContextP c, VAContextID ctx);
VAStatus fva_q_img_fmt(VADriverContextP c, VAImageFormat *fs, int *n);
VAStatus fva_mk_img(VADriverContextP c, VAImageFormat *f, int w, int h, VAImage *im);
VAStatus fva_der_img(VADriverContextP c, VASurfaceID sid, VAImage *im);
VAStatus fva_put_img(VADriverContextP c, VASurfaceID sid, VAImageID iid, int sx, int sy, uint32_t sw, uint32_t sh, int dx, int dy, uint32_t dw, uint32_t dh);
VAStatus fva_get_img(VADriverContextP c, VASurfaceID sid, int x, int y, uint32_t w, uint32_t h, VAImageID iid);

#endif

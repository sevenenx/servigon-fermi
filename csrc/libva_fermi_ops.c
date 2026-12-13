/* libva_fermi_ops.c - VA-API GPU sm_21 VideoProc, IDCT8x8, Deinterlace & Image Ops */
#include "libva_fermi_internal.h"

#include <stdlib.h>
#include <string.h>

static void _gpu_nv12_to_xrgb(fva_drv_t *d, fva_surf_t *s, fva_surf_t *o) {
    uint32_t ysz = s->stride * s->h;
    struct { uint64_t y, uv, dst; uint32_t w, h, ys, uvs, ds; } cb = {
        s->gpu_va, s->gpu_va + ysz, o->gpu_va, o->w, o->h, s->stride, s->stride, o->stride
    };
    fermi_launch(d->gpu, d->k_nv2rgb, (o->w / 4U + 15U) / 16U, (o->h + 7U) / 8U, 1, 16, 8, 1, 48, 0, &cb, sizeof(cb), 1, NULL);
}
static void _gpu_xrgb_to_nv12(fva_drv_t *d, fva_surf_t *s, fva_surf_t *o) {
    uint32_t ysz = o->stride * o->h;
    struct { uint64_t src, y, uv; uint32_t w, h, ss, ys; } cb = {
        s->gpu_va, o->gpu_va, o->gpu_va + ysz, o->w, o->h, s->stride, o->stride
    };
    fermi_launch(d->gpu, d->k_rgb2nv, (o->w / 4U + 15U) / 16U, (o->h / 2U + 7U) / 8U, 1, 16, 8, 1, 56, 0, &cb, sizeof(cb), 1, NULL);
}
static void _gpu_deint(fva_drv_t *d, fva_surf_t *s, fva_surf_t *o, uint32_t mode) {
    struct { uint64_t src, dst; uint32_t w, h, st, mode; } cb = { s->gpu_va, o->gpu_va, o->w, o->h, s->stride, mode };
    fermi_launch(d->gpu, d->k_deint, (o->w / 4U + 15U) / 16U, (o->h + 7U) / 8U, 1, 16, 8, 1, 32, 0, &cb, sizeof(cb), 1, NULL);
    if (s->fourcc == VA_FOURCC_NV12 && o->fourcc == VA_FOURCC_NV12) {
        uint64_t ysz = (uint64_t)s->stride * s->h;
        fermi_dma_copy(d->gpu, s->gpu_va + ysz, o->gpu_va + ysz, (size_t)s->stride * (s->h / 2U), 1, NULL);
    }
}

VAStatus fva_mk_buf(VADriverContextP c, VAContextID ctx, int ty, uint32_t sz, uint32_t ne, void *data, VABufferID *out) {
    (void)ctx; fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    uint32_t id = 0; for (uint32_t j = 1; j < FVA_MAX_BUF; j++) if (!d->bufs[j].used) { id = j; break; }
    if (!id) return VA_STATUS_ERROR_ALLOCATION_FAILED;
    fva_buf_t *b = &d->bufs[id]; memset(b, 0, sizeof(*b));
    b->used = 1; b->type = ty; b->size = (size_t)sz * (ne ? ne : 1U);
    b->data = (uint8_t *)calloc(1, b->size ? b->size : 16U);
    if (data && b->data && b->size) memcpy(b->data, data, b->size);
    *out = id; return VA_STATUS_SUCCESS;
}
VAStatus fva_rm_buf(VADriverContextP c, VABufferID id) {
    fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (id && id < FVA_MAX_BUF && d->bufs[id].used) { free(d->bufs[id].data); memset(&d->bufs[id], 0, sizeof(d->bufs[id])); }
    return VA_STATUS_SUCCESS;
}
VAStatus fva_map_buf(VADriverContextP c, VABufferID id, void **p) {
    fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (!id || id >= FVA_MAX_BUF || !d->bufs[id].used) return VA_STATUS_ERROR_INVALID_PARAMETER;
    fva_buf_t *b = &d->bufs[id];
    if (b->surf_ref > 0 && b->surf_ref < FVA_MAX_SURF) {
        fva_surf_t *s = &d->surfs[b->surf_ref];
        if (s->is_gtt) { fermi_dma_copy(d->gpu, s->gpu_va, s->gtt.gpu_va, s->size, 0, NULL); *p = s->gtt.cpu_ptr; }
        else { fermi_read(d->gpu, s->gpu_va, s->cpu, s->size); *p = s->cpu; }
        return VA_STATUS_SUCCESS;
    }
    *p = b->data; return VA_STATUS_SUCCESS;
}
VAStatus fva_unmap_buf(VADriverContextP c, VABufferID id) {
    fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (id && id < FVA_MAX_BUF && d->bufs[id].surf_ref > 0) {
        fva_surf_t *s = &d->surfs[d->bufs[id].surf_ref];
        if (s->is_gtt) fermi_dma_copy(d->gpu, s->gtt.gpu_va, s->gpu_va, s->size, 0, NULL);
        else fermi_write(d->gpu, s->gpu_va, s->cpu, s->size);
    }
    return VA_STATUS_SUCCESS;
}

VAStatus fva_beg_pic(VADriverContextP c, VAContextID ctx, VASurfaceID tgt) {
    (void)ctx; ((fva_drv_t *)c->pDriverData)->cur_target = tgt; return VA_STATUS_SUCCESS;
}
VAStatus fva_ren_pic(VADriverContextP c, VAContextID ctx, VABufferID *bs, int nb) {
    (void)ctx; fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (!d->cur_target || d->cur_target >= FVA_MAX_SURF) return VA_STATUS_ERROR_INVALID_PARAMETER;
    fva_surf_t *dst = &d->surfs[d->cur_target];
    for (int i = 0; i < nb; i++) {
        if (!bs[i] || bs[i] >= FVA_MAX_BUF || !d->bufs[bs[i]].used) continue;
        fva_buf_t *b = &d->bufs[bs[i]];
        if (b->type == VAProcPipelineParameterBufferType && b->size >= sizeof(VAProcPipelineParameterBuffer)) {
            const VAProcPipelineParameterBuffer *pp = (const VAProcPipelineParameterBuffer *)b->data;
            if (pp->surface > 0 && pp->surface < FVA_MAX_SURF && d->surfs[pp->surface].used) {
                fva_surf_t *src = &d->surfs[pp->surface];
                if (pp->filter_flags & 1U) _gpu_deint(d, src, dst, (pp->filter_flags >> 1) & 1U);
                else if (src->fourcc == VA_FOURCC_NV12 && dst->fourcc == VA_FOURCC_BGRX) _gpu_nv12_to_xrgb(d, src, dst);
                else if (src->fourcc == VA_FOURCC_BGRX && dst->fourcc == VA_FOURCC_NV12) _gpu_xrgb_to_nv12(d, src, dst);
                else fermi_dma_copy(d->gpu, src->gpu_va, dst->gpu_va, src->size < dst->size ? src->size : dst->size, 0, NULL);
            }
        } else if (b->type == VASliceDataBufferType && b->size >= sizeof(fermi_va_idct_hdr_t)) {
            const fermi_va_idct_hdr_t *h = (const fermi_va_idct_hdr_t *)b->data;
            if (h->magic == 0x46494443U && h->n_blocks > 0) {
                size_t bsz = (size_t)h->n_blocks * 64U * 4U;
                if (d->scratch_sz < bsz * 2U) {
                    if (d->scratch_va) fermi_free(d->gpu, d->scratch_va);
                    d->scratch_va = fermi_alloc(d->gpu, bsz * 2U, 4096, 0); d->scratch_sz = bsz * 2U;
                }
                fermi_write(d->gpu, d->scratch_va, b->data + sizeof(*h), bsz);
                uint64_t pva = d->scratch_va + bsz;
                if (h->has_pred) fermi_write(d->gpu, pva, b->data + sizeof(*h) + bsz, bsz);
                struct { uint64_t co, pr, out, cs; uint32_t nb, hp; } cb = { d->scratch_va, pva, dst->gpu_va, d->cos_va, h->n_blocks, h->has_pred };
                fermi_launch(d->gpu, d->k_idct, h->n_blocks, 1, 1, 64, 1, 1, 32, 512, &cb, sizeof(cb), 0, NULL);
            }
        }
    }
    return VA_STATUS_SUCCESS;
}
VAStatus fva_end_pic(VADriverContextP c, VAContextID ctx) {
    (void)ctx; fermi_sync(((fva_drv_t *)c->pDriverData)->gpu, NULL, NULL); return VA_STATUS_SUCCESS;
}

VAStatus fva_q_img_fmt(VADriverContextP c, VAImageFormat *fs, int *n) {
    (void)c; memset(fs, 0, sizeof(*fs) * 2U);
    fs[0].fourcc = VA_FOURCC_NV12; fs[0].bits_per_pixel = 12;
    fs[1].fourcc = VA_FOURCC_BGRX; fs[1].bits_per_pixel = 32; fs[1].depth = 24;
    fs[1].red_mask = 0x00FF0000; fs[1].green_mask = 0x0000FF00; fs[1].blue_mask = 0x000000FF;
    *n = 2; return VA_STATUS_SUCCESS;
}
VAStatus fva_mk_img(VADriverContextP c, VAImageFormat *f, int w, int h, VAImage *im) {
    memset(im, 0, sizeof(*im)); im->format = *f; im->width = (uint16_t)w; im->height = (uint16_t)h;
    int nv = (f->fourcc == VA_FOURCC_NV12);
    im->num_planes = nv ? 2U : 1U; im->pitches[0] = nv ? (uint32_t)w : (uint32_t)w * 4U;
    im->pitches[1] = nv ? (uint32_t)w : 0; im->offsets[1] = nv ? (uint32_t)w * (uint32_t)h : 0;
    im->data_size = nv ? (uint32_t)w * (uint32_t)h * 3U / 2U : (uint32_t)w * (uint32_t)h * 4U;
    fva_mk_buf(c, 0, VAImageBufferType, im->data_size, 1, NULL, &im->buf); im->image_id = im->buf;
    return VA_STATUS_SUCCESS;
}
VAStatus fva_der_img(VADriverContextP c, VASurfaceID sid, VAImage *im) {
    fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (!sid || sid >= FVA_MAX_SURF || !d->surfs[sid].used) return VA_STATUS_ERROR_INVALID_PARAMETER;
    fva_surf_t *s = &d->surfs[sid]; memset(im, 0, sizeof(*im));
    im->format.fourcc = s->fourcc; im->width = (uint16_t)s->w; im->height = (uint16_t)s->h;
    im->data_size = (uint32_t)s->size; im->num_planes = (s->fourcc == VA_FOURCC_NV12) ? 2U : 1U;
    im->pitches[0] = s->stride; im->pitches[1] = s->stride; im->offsets[1] = s->stride * s->h;
    fva_mk_buf(c, 0, VAImageBufferType, 16, 1, NULL, &im->buf);
    d->bufs[im->buf].surf_ref = (int)sid; im->image_id = im->buf;
    return VA_STATUS_SUCCESS;
}
VAStatus fva_put_img(VADriverContextP c, VASurfaceID sid, VAImageID iid, int sx, int sy, uint32_t sw, uint32_t sh, int dx, int dy, uint32_t dw, uint32_t dh) {
    (void)sx;(void)sy;(void)sw;(void)sh;(void)dx;(void)dy;(void)dw;(void)dh;
    fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    if (!sid || sid >= FVA_MAX_SURF || !iid || iid >= FVA_MAX_BUF) return VA_STATUS_ERROR_INVALID_PARAMETER;
    fva_surf_t *s = &d->surfs[sid]; fva_buf_t *b = &d->bufs[iid];
    size_t cp = b->size < s->size ? b->size : s->size;
    if (s->is_gtt) memcpy(s->cpu, b->data, cp); else { memcpy(s->cpu, b->data, cp); fermi_write(d->gpu, s->gpu_va, b->data, cp); }
    return VA_STATUS_SUCCESS;
}
VAStatus fva_get_img(VADriverContextP c, VASurfaceID sid, int x, int y, uint32_t w, uint32_t h, VAImageID iid) {
    (void)x;(void)y;(void)w;(void)h; fva_drv_t *d = (fva_drv_t *)c->pDriverData;
    fva_surf_t *s = &d->surfs[sid]; fva_buf_t *b = &d->bufs[iid];
    size_t cp = b->size < s->size ? b->size : s->size;
    if (s->is_gtt) memcpy(b->data, s->cpu, cp); else fermi_read(d->gpu, s->gpu_va, b->data, cp);
    return VA_STATUS_SUCCESS;
}

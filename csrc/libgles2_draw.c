/* libgles2_draw.c - Arbitrary Attribute Packing, Primitive Expansion & FBO Support */
#include "gles_fermi_internal.h"
#include <GLES2/gl2.h>

#include <stdlib.h>
#include <string.h>

#define SCRATCH_VBO_CAP (4U * 1024U * 1024U)
#define SCRATCH_IBO_CAP (1U * 1024U * 1024U)

static uint32_t _idx_at(const uint8_t *base, uint32_t type, int i) {
    if (type == GL_UNSIGNED_SHORT) return ((const uint16_t *)base)[i];
    if (type == GL_UNSIGNED_BYTE) return base[i];
    return ((const uint32_t *)base)[i];
}

static int _src_idx_for_slot(const fgl_prog_t *pr, uint32_t slot) {
    if (pr && pr->vp && slot < pr->vp->n_attrs) {
        const char *aname = pr->vp->attrs[slot].name;
        for (int i = 0; i < 8; i++)
            if (pr->attr_bind[i][0] && strcmp(pr->attr_bind[i], aname) == 0) return i;
    }
    return (int)slot;
}

void fgl_submit_custom_draw(fgl_ctx_t *c, uint32_t mode, int indexed,
                            int first, int count, uint32_t idx_type, const void *indices) {
    if (!c || count <= 0 || c->n_cdraws >= FGL_MAX_DRAWS) return;
    if (c->cur_prog == 0 || c->cur_prog >= FGL_MAX_PROGS || !c->progs[c->cur_prog].linked) return;
    fgl_prog_t *pr = &c->progs[c->cur_prog];

    /* Ensure GPU scratch VBO/IBO exist */
    if (!c->scratch_vbo_va) c->scratch_vbo_va = fermi_alloc(c->gpu, SCRATCH_VBO_CAP, 4096, 0);
    if (!c->scratch_ibo_va) c->scratch_ibo_va = fermi_alloc(c->gpu, SCRATCH_IBO_CAP, 4096, 0);
    if (!c->scratch_vbo_va || !c->scratch_ibo_va) return;

    /* 1. Build expanded triangle index list */
    const uint8_t *ib_ptr = NULL;
    if (indexed) {
        if (c->bound_ibo && c->bufs[c->bound_ibo].cpu_data)
            ib_ptr = c->bufs[c->bound_ibo].cpu_data + (uintptr_t)indices;
        else ib_ptr = (const uint8_t *)indices;
        if (!ib_ptr) return;
    }
    uint32_t max_tris = (uint32_t)count;
    uint32_t *tri_idx = (uint32_t *)malloc((size_t)max_tris * 3U * 4U);
    if (!tri_idx) return;
    uint32_t n_idx = 0, max_v = 0;

    if (mode == GL_TRIANGLES) {
        for (int i = 0; i + 2 < count; i += 3) {
            uint32_t a = indexed ? _idx_at(ib_ptr, idx_type, i) : (uint32_t)(first + i);
            uint32_t b = indexed ? _idx_at(ib_ptr, idx_type, i + 1) : (uint32_t)(first + i + 1);
            uint32_t d = indexed ? _idx_at(ib_ptr, idx_type, i + 2) : (uint32_t)(first + i + 2);
            tri_idx[n_idx++] = a; tri_idx[n_idx++] = b; tri_idx[n_idx++] = d;
            if (a > max_v) max_v = a;
            if (b > max_v) max_v = b;
            if (d > max_v) max_v = d;
        }
    } else if (mode == GL_TRIANGLE_STRIP && count >= 3) {
        for (int i = 0; i + 2 < count; i++) {
            uint32_t a = indexed ? _idx_at(ib_ptr, idx_type, i) : (uint32_t)(first + i);
            uint32_t b = indexed ? _idx_at(ib_ptr, idx_type, i + 1) : (uint32_t)(first + i + 1);
            uint32_t d = indexed ? _idx_at(ib_ptr, idx_type, i + 2) : (uint32_t)(first + i + 2);
            if (i & 1) { tri_idx[n_idx++] = b; tri_idx[n_idx++] = a; tri_idx[n_idx++] = d; }
            else       { tri_idx[n_idx++] = a; tri_idx[n_idx++] = b; tri_idx[n_idx++] = d; }
            if (a > max_v) max_v = a;
            if (b > max_v) max_v = b;
            if (d > max_v) max_v = d;
        }
    } else if (mode == GL_TRIANGLE_FAN && count >= 3) {
        uint32_t v0 = indexed ? _idx_at(ib_ptr, idx_type, 0) : (uint32_t)first;
        max_v = v0;
        for (int i = 1; i + 1 < count; i++) {
            uint32_t b = indexed ? _idx_at(ib_ptr, idx_type, i) : (uint32_t)(first + i);
            uint32_t d = indexed ? _idx_at(ib_ptr, idx_type, i + 1) : (uint32_t)(first + i + 1);
            tri_idx[n_idx++] = v0; tri_idx[n_idx++] = b; tri_idx[n_idx++] = d;
            if (b > max_v) max_v = b;
            if (d > max_v) max_v = d;
        }
    }
    if (n_idx == 0) { free(tri_idx); return; }

    /* 2. Pack vertices [0..max_v] into canonical 64B (4 x vec4) 0x9197 layout */
    uint32_t nv = max_v + 1U;
    size_t vbytes = (size_t)nv * 64U, ibytes = (size_t)n_idx * 4U;
    if (c->scratch_vbo_pos + vbytes > SCRATCH_VBO_CAP || c->scratch_ibo_pos + ibytes > SCRATCH_IBO_CAP) {
        fgl_flush_frame(c);
    }
    float *vpack = (float *)calloc((size_t)nv * 16U, sizeof(float));
    if (!vpack) { free(tri_idx); return; }
    for (uint32_t v = 0; v < nv; v++) {
        vpack[v * 16U + 3] = 1.0f; vpack[v * 16U + 11] = 1.0f; /* default w=1 for attr0, attr2 */
    }
    for (uint32_t slot = 0; slot < 4; slot++) {
        int ai = _src_idx_for_slot(pr, slot);
        if (ai < 0 || ai >= 8 || !c->attribs[ai].enabled) continue;
        const fgl_attrib_t *at = &c->attribs[ai];
        const uint8_t *src = (at->vbo && at->vbo < FGL_MAX_OBJS && c->bufs[at->vbo].cpu_data)
            ? (c->bufs[at->vbo].cpu_data + at->offset) : (const uint8_t *)at->offset;
        if (!src) continue;
        int stride = at->stride ? at->stride : (at->size * 4);
        int nc = at->size > 4 ? 4 : at->size;
        for (uint32_t v = 0; v < nv; v++) {
            const float *fp = (const float *)(src + (size_t)v * (size_t)stride);
            for (int k = 0; k < nc; k++) vpack[v * 16U + slot * 4U + (uint32_t)k] = fp[k];
        }
    }

    uint64_t v_va = c->scratch_vbo_va + c->scratch_vbo_pos;
    uint64_t i_va = c->scratch_ibo_va + c->scratch_ibo_pos;
    fermi_write(c->gpu, v_va, vpack, vbytes);
    fermi_write(c->gpu, i_va, tri_idx, ibytes);
    c->scratch_vbo_pos = (c->scratch_vbo_pos + vbytes + 255U) & ~255U;
    c->scratch_ibo_pos = (c->scratch_ibo_pos + ibytes + 255U) & ~255U;
    free(vpack); free(tri_idx);

    /* 3. Queue custom 0x9197 draw with snapshot of VP/FP CB0 */
    uint32_t di = c->n_cdraws++;
    fermi_3d_draw_t *dr = &c->cdraws[di];
    memset(dr, 0, sizeof(*dr));
    memcpy(c->ccb_vp[di], pr->vp_cb0, sizeof(pr->vp_cb0));
    memcpy(c->ccb_fp[di], pr->fp_cb0, sizeof(pr->fp_cb0));
    dr->mesh = (fermi_mesh_t){ v_va, (uint32_t)vbytes, i_va, (uint32_t)ibytes, n_idx };
    dr->vp_off = pr->vp_off; dr->vp_gpr = pr->vp_gpr;
    dr->fp_off = pr->fp_off; dr->fp_gpr = pr->fp_gpr;
    dr->vp_cb0 = c->ccb_vp[di]; dr->vp_cb0_words = 64;
    dr->fp_cb0 = c->ccb_fp[di]; dr->fp_cb0_words = 64;
    dr->v_stride = 64;
    dr->tex_slot = (c->bound_tex && c->texs[c->bound_tex].valid) ? c->texs[c->bound_tex].tex_slot : c->default_tex;
    dr->flags = c->flags;
    c->dirty = 1;
}

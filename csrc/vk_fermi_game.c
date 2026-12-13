/* vk_fermi_game.c - Game-Ready Vulkan 1.1+ / DXVK Layer (Shadow/MSAA4/Cube/DXT/UBO/Indirect/DynState) */
#include "vk_fermi_internal.h"

#include <stdlib.h>
#include <string.h>

static uint32_t _vk_vtx_fmt(uint32_t vk_fmt, uint32_t off) {
    uint32_t sz = 0x38200000U; /* R32G32B32A32_SFLOAT */
    if (vk_fmt == 106U) sz = 0x38400000U;      /* R32G32B32_SFLOAT */
    else if (vk_fmt == 103U) sz = 0x38800000U; /* R32G32_SFLOAT */
    else if (vk_fmt == 100U) sz = 0x3A400000U; /* R32_SFLOAT */
    else if (vk_fmt == 37U)  sz = 0x11400000U; /* R8G8B8A8_UNORM */
    return sz | ((off & 0x3FFFU) << 7);
}

int vk_fermi_ensure_3d(VkDevice dev, uint32_t w, uint32_t h) {
    uint32_t rw = w ? ((w + 15U) & ~15U) : 512U, rh = h ? h : 512U;
    if (dev->st3d_ready && dev->st3d.width == rw && dev->st3d.height == rh) return 0;
    if (!dev->st3d_ready) {
        if (fermi_3d_init(dev->gpu, &dev->st3d, rw, rh, dev->shader_dir) != 0) return -1;
        uint8_t wh[32 * 32 * 4]; memset(wh, 0xFF, sizeof(wh));
        fermi_3d_upload_tex(dev->gpu, &dev->st3d, 32, 32, wh, 1, &dev->default_tex);
        dev->st3d_ready = 1; return 0;
    }
    dev->st3d.width = rw; dev->st3d.height = rh; dev->st3d.pitch = rw * 4U;
    return 0;
}

VkResult VKAPI_CALL vk_fermi_CreateSampler(VkDevice d, const VkSamplerCreateInfo *ci, const void *a, VkSampler *out) {
    (void)d; (void)a;
    VkSampler s = (VkSampler)calloc(1, sizeof(*s));
    if (!s) return VK_ERROR_OUT_OF_HOST_MEMORY;
    if (ci) {
        s->mag_filter = ci->magFilter; s->min_filter = ci->minFilter; s->mip_mode = ci->mipmapMode;
        s->addr_u = ci->addressModeU; s->addr_v = ci->addressModeV;
        s->cmp_en = ci->compareEnable; s->cmp_op = ci->compareOp;
    }
    *out = s; return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_CreateRP(VkDevice d, const VkRenderPassCreateInfo *ci, const void *a, VkRenderPass *out) {
    (void)d; (void)a;
    VkRenderPass rp = (VkRenderPass)calloc(1, sizeof(*rp));
    if (!rp) return VK_ERROR_OUT_OF_HOST_MEMORY;
    if (ci && ci->attachmentCount > 0 && ci->pAttachments) {
        uint32_t f = ci->pAttachments[0].format;
        if (f == 100U || f == 126U || f == 129U) rp->is_shadow_rp = 1;
        if (ci->pAttachments[0].samples >= 4U) rp->msaa4 = 1;
    }
    *out = rp; return VK_SUCCESS;
}

void vk_fermi_parse_gfx_pipe(VkPipeline p, const VkGraphicsPipelineCreateInfo *ci) {
    p->v_stride = 64U; p->flags = 1U | 4U | 8U; p->depth_func = 0x201U;
    if (!ci) return;
    const VkPipelineVertexInputStateCreateInfo *vi = (const VkPipelineVertexInputStateCreateInfo *)ci->pVertexInputState;
    if (vi && vi->vertexBindingDescriptionCount > 0 && vi->pVertexBindingDescriptions) {
        p->v_stride = vi->pVertexBindingDescriptions[0].stride; p->is_adv = 1;
    }
    if (vi && vi->vertexAttributeDescriptionCount > 0 && vi->pVertexAttributeDescriptions) {
        for (uint32_t k = 0; k < 4U; k++) p->vtx_fmt[k] = 0x38200000U;
        for (uint32_t a = 0; a < vi->vertexAttributeDescriptionCount; a++) {
            uint32_t loc = vi->pVertexAttributeDescriptions[a].location;
            if (loc < 4U) p->vtx_fmt[loc] = _vk_vtx_fmt(vi->pVertexAttributeDescriptions[a].format, vi->pVertexAttributeDescriptions[a].offset);
        }
        p->has_vtx_fmt = 1; p->is_adv = 1;
    }
    const VkPipelineRasterizationStateCreateInfo *rs = (const VkPipelineRasterizationStateCreateInfo *)ci->pRasterizationState;
    if (rs) { if (rs->cullMode) p->flags |= 1U; else p->flags &= ~1U; p->is_adv = 1; }
    const VkPipelineDepthStencilStateCreateInfo *ds = (const VkPipelineDepthStencilStateCreateInfo *)ci->pDepthStencilState;
    if (ds) {
        if (ds->depthTestEnable) p->flags |= 4U; else p->flags &= ~4U;
        if (ds->depthWriteEnable) p->flags |= 8U; else p->flags &= ~8U;
        p->depth_func = 0x200U + (ds->depthCompareOp & 7U); p->is_adv = 1;
    }
    const VkPipelineColorBlendStateCreateInfo *cb = (const VkPipelineColorBlendStateCreateInfo *)ci->pColorBlendState;
    if (cb && cb->attachmentCount > 0 && cb->pAttachments && cb->pAttachments[0].blendEnable) { p->flags |= 2U; p->is_adv = 1; }
    const VkPipelineMultisampleStateCreateInfo *ms = (const VkPipelineMultisampleStateCreateInfo *)ci->pMultisampleState;
    if (ms && ms->rasterizationSamples >= 4U) { p->msaa4 = 1; p->is_adv = 1; }
}

int vk_fermi_upload_buf_img(VkDevice dev, uint64_t src_va, VkImage im, uint32_t w, uint32_t h) {
    if (!im) return -1;
    if (vk_fermi_ensure_3d(dev, w, h) != 0) return -1;
    fermi_adv_tex_t at; memset(&at, 0, sizeof(at));
    if (im->is_cube) {
        size_t fsz = (size_t)w * h * 4U; uint8_t *buf = (uint8_t *)malloc(fsz * 6U);
        if (!buf) return -1;
        fermi_read(dev->gpu, src_va, buf, fsz * 6U);
        const void *faces[6] = { buf, buf+fsz, buf+2*fsz, buf+3*fsz, buf+4*fsz, buf+5*fsz };
        int rc = fermi_tex_upload_cube(dev->gpu, &dev->st3d, w, faces, &at);
        free(buf); if (rc != 0) return rc;
        im->tic_slot = at.tic_slot; im->bl_va = at.bl_va; im->tile_mode = at.tile_mode; im->has_tic = 1; return 0;
    }
    if (im->format == 131U || im->format == 132U || im->format == 137U || im->format == 139U) {
        uint32_t fmt = (im->format >= 137U) ? FERMI_TEX_DXT5 : FERMI_TEX_DXT1;
        size_t bsz = (size_t)((w + 3U) / 4U) * ((h + 3U) / 4U) * (fmt == FERMI_TEX_DXT5 ? 16U : 8U);
        uint8_t *blk = (uint8_t *)malloc(bsz); if (!blk) return -1;
        fermi_read(dev->gpu, src_va, blk, bsz);
        int rc = fermi_tex_upload_dxt(dev->gpu, &dev->st3d, w, h, fmt, blk, bsz, 1, &at);
        free(blk); if (rc != 0) return rc;
        im->tic_slot = at.tic_slot; im->bl_va = at.bl_va; im->tile_mode = at.tile_mode; im->has_tic = 1; return 0;
    }
    size_t sz = (size_t)w * h * 4U;
    if (im->mip_levels > 1U) {
        uint8_t *px = (uint8_t *)malloc(sz); if (!px) return -1;
        fermi_read(dev->gpu, src_va, px, sz);
        int rc = fermi_tex_upload_mips(dev->gpu, &dev->st3d, w, h, px, im->mip_levels, &at);
        free(px); if (rc != 0) return rc;
        im->tic_slot = at.tic_slot; im->bl_va = at.bl_va; im->tile_mode = at.tile_mode; im->has_tic = 1; return 0;
    }
    if (im->usage & 0x04U) {
        uint8_t *px = (uint8_t *)malloc(sz); if (!px) return -1;
        fermi_read(dev->gpu, src_va, px, sz);
        int rc = fermi_3d_upload_tex(dev->gpu, &dev->st3d, w, h, px, 1, &im->tic_slot);
        free(px); if (rc != 0) return rc;
        im->has_tic = 1;
    }
    return im->gpu_va ? fermi_dma_copy(dev->gpu, src_va, im->gpu_va, sz, 0, NULL) : 0;
}

void vk_fermi_fill_adv_draw(VkDevice dev, fermi_adv_draw_t *ad, VkPipeline p, VkDescriptorSet ds,
                            const uint32_t *pc, uint64_t vb, uint32_t vsz, uint64_t ib, uint32_t isz,
                            uint32_t icnt, uint32_t fidx, uint32_t inst, uint32_t fvtx, uint32_t vcnt,
                            uint32_t dflags, uint32_t dcmp) {
    memset(ad, 0, sizeof(*ad));
    ad->base.vp_off = p->vp_off; ad->base.vp_gpr = p->vp_gpr; ad->base.fp_off = p->fp_off; ad->base.fp_gpr = p->fp_gpr;
    ad->base.vp_cb0 = pc; ad->base.vp_cb0_words = 48; ad->base.fp_cb0 = pc; ad->base.fp_cb0_words = 48;
    ad->base.v_stride = p->v_stride; ad->base.tex_slot = dev->default_tex;
    ad->base.flags = dflags; ad->depth_func = dcmp; ad->instances = inst ? inst : 1U; ad->first_idx = fidx;
    if (p->has_vtx_fmt) { memcpy(ad->vtx_fmt, p->vtx_fmt, 16); ad->has_vtx_fmt = 1; }
    if (icnt > 0) ad->base.mesh = (fermi_mesh_t){ vb, vsz, ib, isz, icnt };
    else { ad->base.mesh = (fermi_mesh_t){ vb, vsz, 0, 0, 0 }; ad->base.first_vtx = fvtx; ad->base.vtx_count = vcnt; }
    for (uint32_t u = 0; u < 8U; u++) ad->tex_units[u] = 0xFFFFFFFFU;
    if (ds) {
        for (uint32_t b = 0; b < 4U; b++) {
            if (ds->ubo_va[b] && ds->ubo_sz[b]) {
                ad->vp_ubo_va[b] = ad->fp_ubo_va[b] = ds->ubo_va[b];
                ad->vp_ubo_sz[b] = ad->fp_ubo_sz[b] = ds->ubo_sz[b];
            }
        }
        if (ds->has_img) {
            ad->has_tex_units = 1;
            for (uint32_t u = 0; u < 8U; u++)
                if (ds->img_view[u] && ds->img_view[u]->img && ds->img_view[u]->img->has_tic)
                    ad->tex_units[u] = ds->img_view[u]->img->tic_slot;
        }
    }
}

int vk_fermi_exec_adv_rp(VkDevice dev, VkFramebuffer fb, const float clr[4], const fermi_adv_draw_t *ds, uint32_t cnt) {
    VkImage im = fb->color_img;
    uint32_t sw = fb->msaa4 ? fb->width * 2U : fb->width, sh = fb->msaa4 ? fb->height * 2U : fb->height;
    uint32_t tm = fermi_adv_tile_mode(sh);
    if (im && !im->bl_va) { im->bl_va = fermi_bl_alloc((size_t)((sw * 4U + 63U) & ~63U) * ((sh + 127U) & ~127U)); im->tile_mode = tm; }
    fermi_adv_pass_t p; memset(&p, 0, sizeof(p));
    p.w = fb->width; p.h = fb->height; p.n_rt = 1; p.msaa4 = (uint32_t)fb->msaa4; p.tile_mode = tm;
    p.rt_va[0] = (im && im->bl_va) ? im->bl_va : FERMI_VA_TILED_RT;
    p.rt_fmt[0] = fb->is_shadow_fb ? FERMI_RT_FMT_R32F : FERMI_RT_FMT_RGBA8;
    memcpy(p.clear_rgba, clr, 16); p.clear_mask = 0x3DU;
    int rc = fermi_adv_render(dev->gpu, &dev->st3d, &p, ds, cnt, NULL);
    if (rc != 0) return rc;
    if (im && fb->is_shadow_fb && !im->has_tic) {
        rc = fermi_tex_create_rt_view(dev->gpu, &dev->st3d, im->bl_va, fb->width, fb->height, tm, 1, 1, 0, &im->tic_slot);
        if (rc == 0) im->has_tic = 1;
    } else if (im && !fb->msaa4 && !fb->is_shadow_fb && im->gpu_va) {
        rc = fermi_adv_detile_rt(dev->gpu, p.rt_va[0], im->gpu_va, fb->width, fb->height, 4, tm);
    }
    return rc;
}

int vk_fermi_exec_resolve(VkDevice dev, VkImage src, VkImage dst, uint32_t w, uint32_t h) {
    if (!src || !dst || !src->bl_va) return -1;
    if (vk_fermi_ensure_3d(dev, w, h) != 0) return -1;
    uint32_t tm = fermi_adv_tile_mode(h);
    if (!dst->bl_va) { dst->bl_va = fermi_bl_alloc((size_t)((w * 4U + 63U) & ~63U) * ((h + 127U) & ~127U)); dst->tile_mode = tm; }
    int rc = fermi_adv_resolve_msaa4(dev->gpu, &dev->st3d, src->bl_va, dst->bl_va, w, h);
    if (rc == 0 && dst->gpu_va) rc = fermi_adv_detile_rt(dev->gpu, dst->bl_va, dst->gpu_va, w, h, 4, tm);
    return rc;
}

int vk_fermi_exec_blit(VkDevice dev, VkImage src, VkImage dst, uint32_t w, uint32_t h) {
    if (!src || !dst) return -1;
    if (src->bl_va && dst->gpu_va) return fermi_adv_detile_rt(dev->gpu, src->bl_va, dst->gpu_va, w, h, 4, src->tile_mode);
    if (src->gpu_va && dst->gpu_va) return fermi_dma_copy(dev->gpu, src->gpu_va, dst->gpu_va, (size_t)w * h * 4U, 0, NULL);
    return 0;
}

static void VKAPI_CALL _trimCP(VkDevice d, VkCommandPool p, VkFlags f) { (void)d; (void)p; (void)f; }
static void VKAPI_CALL _getDSL(VkDevice d, const void *ci, void *sup) { (void)d; (void)ci; if (sup) *((uint32_t *)((uint8_t *)sup + 16)) = 1U; }
static void VKAPI_CALL _noop2(VkCommandBuffer cb, uint32_t a) { (void)cb; (void)a; }
static void VKAPI_CALL _noop3(VkCommandBuffer cb, uint32_t a, const void *b) { (void)cb; (void)a; (void)b; }

PFN_vkVoidFunction vk_fermi_lookup_game_dev(const char *n) {
    if (strcmp(n, "vkTrimCommandPool") == 0 || strcmp(n, "vkTrimCommandPoolKHR") == 0) return (PFN_vkVoidFunction)_trimCP;
    if (strcmp(n, "vkGetDescriptorSetLayoutSupport") == 0 || strcmp(n, "vkGetDescriptorSetLayoutSupportKHR") == 0) return (PFN_vkVoidFunction)_getDSL;
    if (strcmp(n, "vkCmdSetFrontFaceEXT") == 0 || strcmp(n, "vkCmdSetPrimitiveTopologyEXT") == 0) return (PFN_vkVoidFunction)_noop2;
    if (strcmp(n, "vkCmdSetViewportWithCountEXT") == 0 || strcmp(n, "vkCmdSetScissorWithCountEXT") == 0) return (PFN_vkVoidFunction)_noop3;
    return NULL;
}

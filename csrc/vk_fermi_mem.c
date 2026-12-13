/* vk_fermi_mem.c - Vulkan 1.1+ Memory, Buffers, Images, SPIR-V Shaders & Pipelines */
#include "vk_fermi_internal.h"

#include <stdlib.h>
#include <string.h>

VkResult VKAPI_CALL vk_fermi_AllocMem(VkDevice d, const VkMemoryAllocateInfo *ai, const void *a, VkDeviceMemory *out) {
    (void)a;
    VkDeviceMemory m = (VkDeviceMemory)calloc(1, sizeof(*m));
    if (!m) return VK_ERROR_OUT_OF_HOST_MEMORY;
    m->size = (size_t)ai->allocationSize; m->dev = d;
    if (ai->memoryTypeIndex == 1U && fermi_gtt_alloc(d->gpu, m->size, &m->gtt) == 0) {
        m->is_gtt = 1; m->gpu_va = m->gtt.gpu_va; m->mapped = m->gtt.cpu_ptr;
        *out = m; return VK_SUCCESS;
    }
    uint64_t va = fermi_alloc(d->gpu, m->size, 4096, 0);
    if (!va) { free(m); return VK_ERROR_OUT_OF_DEVICE_MEMORY; }
    m->gpu_va = va; *out = m; return VK_SUCCESS;
}

void VKAPI_CALL vk_fermi_FreeMem(VkDevice d, VkDeviceMemory m, const void *a) {
    (void)a; if (!m) return;
    if (m->is_gtt) fermi_gtt_free(d->gpu, &m->gtt);
    else { free(m->mapped); fermi_free(d->gpu, m->gpu_va); }
    free(m);
}

VkResult VKAPI_CALL vk_fermi_MapMem(VkDevice d, VkDeviceMemory m, VkDeviceSize off, VkDeviceSize sz, VkFlags fl, void **pp) {
    (void)fl;
    if (m->is_gtt) { *pp = (uint8_t *)m->gtt.cpu_ptr + off; return VK_SUCCESS; }
    size_t len = (sz == ~0ULL || off + sz > m->size) ? (m->size - (size_t)off) : (size_t)sz;
    if (!m->mapped) m->mapped = calloc(1, m->size);
    if (!m->mapped) return VK_ERROR_OUT_OF_HOST_MEMORY;
    if (fermi_read(d->gpu, m->gpu_va + off, (uint8_t *)m->mapped + off, len) != 0)
        return VK_ERROR_DEVICE_LOST;
    *pp = (uint8_t *)m->mapped + off;
    return VK_SUCCESS;
}

void VKAPI_CALL vk_fermi_UnmapMem(VkDevice d, VkDeviceMemory m) {
    if (!m || m->is_gtt || !m->mapped) return;
    fermi_write(d->gpu, m->gpu_va, m->mapped, m->size);
}

VkResult VKAPI_CALL vk_fermi_CreateBuf(VkDevice d, const VkBufferCreateInfo *ci, const void *a, VkBuffer *out) {
    (void)d; (void)a;
    VkBuffer b = (VkBuffer)calloc(1, sizeof(*b));
    if (!b) return VK_ERROR_OUT_OF_HOST_MEMORY;
    b->size = (size_t)ci->size; *out = b; return VK_SUCCESS;
}
void VKAPI_CALL vk_fermi_DestroyBuf(VkDevice d, VkBuffer b, const void *a) { (void)d; (void)a; free(b); }
void VKAPI_CALL vk_fermi_GetBufReq(VkDevice d, VkBuffer b, VkMemoryRequirements *r) {
    (void)d; r->size = (b->size + 255U) & ~255U; r->alignment = 256; r->memoryTypeBits = 3U;
}
VkResult VKAPI_CALL vk_fermi_BindBuf(VkDevice d, VkBuffer b, VkDeviceMemory m, VkDeviceSize off) {
    (void)d; b->mem = m; b->mem_off = (size_t)off; b->gpu_va = m->gpu_va + off; return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_CreateImg(VkDevice d, const VkImageCreateInfo *ci, const void *a, VkImage *out) {
    (void)d; (void)a;
    VkImage im = (VkImage)calloc(1, sizeof(*im));
    if (!im) return VK_ERROR_OUT_OF_HOST_MEMORY;
    im->width = ci->extent.width; im->height = ci->extent.height; im->format = ci->format;
    im->mip_levels = ci->mipLevels ? ci->mipLevels : 1U;
    im->layers = ci->arrayLayers ? ci->arrayLayers : 1U;
    im->samples = ci->samples ? ci->samples : 1U;
    im->flags = ci->flags; im->usage = ci->usage;
    im->is_r32f = (ci->format == 100U || ci->format == 126U || ci->format == 129U);
    im->is_cube = ((ci->flags & 0x10U) != 0 || ci->arrayLayers == 6U);
    *out = im; return VK_SUCCESS;
}
void VKAPI_CALL vk_fermi_DestroyImg(VkDevice d, VkImage im, const void *a) { (void)d; (void)a; free(im); }
void VKAPI_CALL vk_fermi_GetImgReq(VkDevice d, VkImage im, VkMemoryRequirements *r) {
    (void)d; size_t sz = (size_t)im->width * im->height * 4U * (im->layers ? im->layers : 1U);
    r->size = (sz + 4095U) & ~4095U; r->alignment = 4096; r->memoryTypeBits = 1;
}
VkResult VKAPI_CALL vk_fermi_BindImg(VkDevice d, VkImage im, VkDeviceMemory m, VkDeviceSize off) {
    (void)d; im->mem = m; im->gpu_va = m->gpu_va + off; return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_CreateImgView(VkDevice d, const VkImageViewCreateInfo *ci, const void *a, VkImageView *out) {
    (void)d; (void)a;
    VkImageView v = (VkImageView)calloc(1, sizeof(*v));
    if (!v) return VK_ERROR_OUT_OF_HOST_MEMORY;
    v->img = ci->image; v->view_type = ci->viewType; v->format = ci->format;
    *out = v; return VK_SUCCESS;
}
void VKAPI_CALL vk_fermi_DestroyImgView(VkDevice d, VkImageView v, const void *a) { (void)d; (void)a; free(v); }

VkResult VKAPI_CALL vk_fermi_CreateShader(VkDevice d, const VkShaderModuleCreateInfo *ci, const void *a, VkShaderModule *out) {
    (void)a;
    VkShaderModule sm = (VkShaderModule)calloc(1, sizeof(*sm));
    fsc_prog_t *prog = (fsc_prog_t *)calloc(1, sizeof(*prog));
    if (!sm || !prog) { free(sm); free(prog); return VK_ERROR_OUT_OF_HOST_MEMORY; }
    if (fsc_compile_spirv(ci->pCode, ci->codeSize / 4U, NULL, prog) != 0) {
        free(sm); free(prog); return VK_ERROR_INITIALIZATION_FAILED;
    }
    sm->stage = prog->stage; sm->gpr = prog->gpr;
    sm->local_x = prog->local_x; sm->local_y = prog->local_y; sm->local_z = prog->local_z;
    if (prog->bytes > 0) {
        if (fermi_load_code(d->gpu, prog->bin, prog->bytes, &sm->code_off) != 0) {
            free(sm); free(prog); return VK_ERROR_OUT_OF_DEVICE_MEMORY;
        }
        sm->compiled = 1;
    }
    free(prog);
    *out = sm;
    return VK_SUCCESS;
}
void VKAPI_CALL vk_fermi_DestroyShader(VkDevice d, VkShaderModule sm, const void *a) { (void)d; (void)a; free(sm); }

VkResult VKAPI_CALL vk_fermi_CreateStubObj(VkDevice d, const void *ci, const void *a, void **out) {
    (void)d; (void)ci; (void)a;
    *out = calloc(1, 16);
    return *out ? VK_SUCCESS : VK_ERROR_OUT_OF_HOST_MEMORY;
}
void VKAPI_CALL vk_fermi_DestroyStubObj(VkDevice d, void *obj, const void *a) { (void)d; (void)a; free(obj); }

VkResult VKAPI_CALL vk_fermi_WaitFences(VkDevice d, uint32_t n, const VkFence *fs, VkBool32 all, uint64_t to) {
    (void)n; (void)fs; (void)all; (void)to;
    return (d && d->gpu && fermi_sync(d->gpu, NULL, NULL) == 0) ? VK_SUCCESS : VK_SUCCESS;
}
VkResult VKAPI_CALL vk_fermi_ResetFences(VkDevice d, uint32_t n, const VkFence *fs) {
    (void)d; for (uint32_t i = 0; i < n; i++) if (fs[i]) fs[i]->signaled = 0; return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_CreateFB(VkDevice d, const VkFramebufferCreateInfo *ci, const void *a, VkFramebuffer *out) {
    (void)d; (void)a;
    VkFramebuffer fb = (VkFramebuffer)calloc(1, sizeof(*fb));
    if (!fb) return VK_ERROR_OUT_OF_HOST_MEMORY;
    fb->width = ci->width; fb->height = ci->height;
    if (ci->attachmentCount > 0 && ci->pAttachments) fb->color_img = ci->pAttachments[0]->img;
    if (ci->attachmentCount > 1 && ci->pAttachments) fb->depth_img = ci->pAttachments[1]->img;
    if (fb->color_img) { fb->is_shadow_fb = fb->color_img->is_r32f; fb->msaa4 = (fb->color_img->samples >= 4U); }
    *out = fb; return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_AllocDS(VkDevice d, const VkDescriptorSetAllocateInfo *ai, VkDescriptorSet *out) {
    (void)d;
    for (uint32_t i = 0; i < ai->descriptorSetCount; i++) {
        out[i] = (VkDescriptorSet)calloc(1, sizeof(*out[i]));
        if (!out[i]) return VK_ERROR_OUT_OF_HOST_MEMORY;
    }
    return VK_SUCCESS;
}

void VKAPI_CALL vk_fermi_UpdateDS(VkDevice d, uint32_t wc, const VkWriteDescriptorSet *ws, uint32_t cc, const void *cs) {
    (void)d; (void)cc; (void)cs;
    for (uint32_t i = 0; i < wc; i++) {
        uint32_t b = ws[i].dstBinding, dt = ws[i].descriptorType;
        if (ws[i].pBufferInfo && b < VK_MAX_BINDS) {
            VkBuffer buf = ws[i].pBufferInfo[0].buffer;
            uint64_t va = buf->gpu_va + ws[i].pBufferInfo[0].offset;
            uint32_t sz = (ws[i].pBufferInfo[0].range == ~0ULL) ? (uint32_t)buf->size : (uint32_t)ws[i].pBufferInfo[0].range;
            ws[i].dstSet->buf_va[b] = va; ws[i].dstSet->buf_sz[b] = sz;
            if ((dt == 6U || dt == 8U) && b < 4U) { ws[i].dstSet->ubo_va[b] = va; ws[i].dstSet->ubo_sz[b] = sz; ws[i].dstSet->has_ubo = 1; }
        }
        if (ws[i].pImageInfo && b < VK_MAX_BINDS) {
            ws[i].dstSet->img_view[b] = ws[i].pImageInfo[0].imageView;
            ws[i].dstSet->sampler[b] = ws[i].pImageInfo[0].sampler;
            ws[i].dstSet->has_img = 1;
        }
    }
}

VkResult VKAPI_CALL vk_fermi_CreateCompPipe(VkDevice d, VkPipelineCache pc, uint32_t cnt,
                                            const VkComputePipelineCreateInfo *cis, const void *a, VkPipeline *out) {
    (void)d; (void)pc; (void)a;
    for (uint32_t i = 0; i < cnt; i++) {
        VkPipeline p = (VkPipeline)calloc(1, sizeof(*p));
        if (!p) return VK_ERROR_OUT_OF_HOST_MEMORY;
        VkShaderModule sm = cis[i].stage.module;
        p->is_compute = 1; p->code_off = sm->code_off; p->gpr = sm->gpr;
        p->local_x = sm->local_x; p->local_y = sm->local_y; p->local_z = sm->local_z;
        out[i] = p;
    }
    return VK_SUCCESS;
}

VkResult VKAPI_CALL vk_fermi_CreateGfxPipe(VkDevice d, VkPipelineCache pc, uint32_t cnt,
                                           const VkGraphicsPipelineCreateInfo *cis, const void *a, VkPipeline *out) {
    (void)d; (void)pc; (void)a;
    for (uint32_t i = 0; i < cnt; i++) {
        VkPipeline p = (VkPipeline)calloc(1, sizeof(*p));
        if (!p) return VK_ERROR_OUT_OF_HOST_MEMORY;
        p->is_compute = 0;
        int has_vp = 0, has_fp = 0;
        for (uint32_t s = 0; cis && s < cis[i].stageCount && cis[i].pStages; s++) {
            VkShaderModule sm = cis[i].pStages[s].module;
            if (!sm || !sm->compiled) continue;
            if (cis[i].pStages[s].stage == 0x01U || sm->stage == FSC_STAGE_VP) { p->vp_off = sm->code_off; p->vp_gpr = sm->gpr; has_vp = 1; }
            if (cis[i].pStages[s].stage == 0x10U || sm->stage == FSC_STAGE_FP) { p->fp_off = sm->code_off; p->fp_gpr = sm->gpr; has_fp = 1; }
        }
        p->has_custom_gfx = (has_vp && has_fp);
        vk_fermi_parse_gfx_pipe(p, cis ? &cis[i] : NULL);
        out[i] = p;
    }
    return VK_SUCCESS;
}

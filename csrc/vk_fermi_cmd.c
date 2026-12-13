/* vk_fermi_cmd.c - Vulkan 1.1+ Command Recording, GF108M Execution & Dispatch Table */
#include "vk_fermi_internal.h"

#include <stdlib.h>
#include <string.h>

static vk_rec_cmd_t *_rec(VkCommandBuffer cb, uint32_t op) {
    if (cb->n_cmds >= VK_MAX_CMDS) return NULL;
    vk_rec_cmd_t *c = &cb->cmds[cb->n_cmds++]; memset(c, 0, sizeof(*c)); c->op = op; return c;
}
static VkResult VKAPI_CALL _allocCB(VkDevice d, const VkCommandBufferAllocateInfo *ai, VkCommandBuffer *out) {
    for (uint32_t i = 0; i < ai->commandBufferCount; i++) {
        out[i] = (VkCommandBuffer)calloc(1, sizeof(*out[i]));
        if (!out[i]) return VK_ERROR_OUT_OF_HOST_MEMORY;
        out[i]->loader_magic = VK_ICD_LOADER_MAGIC; out[i]->dev = d;
    }
    return VK_SUCCESS;
}
static void VKAPI_CALL _freeCB(VkDevice d, VkCommandPool p, uint32_t n, const VkCommandBuffer *cbs) { (void)d; (void)p; for (uint32_t i = 0; i < n; i++) free(cbs[i]); }
static VkResult VKAPI_CALL _beginCB(VkCommandBuffer cb, const void *bi) { (void)bi; cb->n_cmds = 0; return VK_SUCCESS; }
static VkResult VKAPI_CALL _endCB(VkCommandBuffer cb) { (void)cb; return VK_SUCCESS; }
static void VKAPI_CALL _cmdBindPipe(VkCommandBuffer cb, uint32_t bp, VkPipeline p) { vk_rec_cmd_t *c = _rec(cb, VK_OP_BIND_PIPE); if (c) { c->u0 = bp; c->ptr0 = (uintptr_t)p; } }
static void VKAPI_CALL _cmdBindDS(VkCommandBuffer cb, uint32_t bp, VkPipelineLayout l, uint32_t f, uint32_t n, const VkDescriptorSet *ds, uint32_t dc, const uint32_t *doff) { (void)bp;(void)l;(void)f;(void)dc;(void)doff; vk_rec_cmd_t *c = _rec(cb, VK_OP_BIND_DS); if (c && n > 0) c->ptr0 = (uintptr_t)ds[0]; }
static void VKAPI_CALL _cmdPushConst(VkCommandBuffer cb, VkPipelineLayout l, VkFlags st, uint32_t off, uint32_t sz, const void *val) { (void)l;(void)st; vk_rec_cmd_t *c = _rec(cb, VK_OP_PUSH_CONST); if (c && off + sz <= sizeof(c->data)) { c->u0 = off; c->u1 = sz; memcpy(c->data, val, sz); } }
static void VKAPI_CALL _cmdDispatch(VkCommandBuffer cb, uint32_t gx, uint32_t gy, uint32_t gz) { vk_rec_cmd_t *c = _rec(cb, VK_OP_DISPATCH); if (c) { c->u0 = gx; c->u1 = gy; c->u2 = gz; } }
static void VKAPI_CALL _cmdDispatchInd(VkCommandBuffer cb, VkBuffer b, VkDeviceSize off) { vk_rec_cmd_t *c = _rec(cb, VK_OP_DISPATCH_IND); if (c && b) c->ptr0 = b->gpu_va + off; }
static void VKAPI_CALL _cmdResetQP(VkCommandBuffer cb, void *qp, uint32_t f, uint32_t n) { vk_rec_cmd_t *c = _rec(cb, VK_OP_RESET_QP); if (c) { c->ptr0 = (uintptr_t)qp; c->u0 = f; c->u1 = n; } }
static void VKAPI_CALL _cmdWriteTS(VkCommandBuffer cb, VkFlags st, void *qp, uint32_t q) { (void)st; vk_rec_cmd_t *c = _rec(cb, VK_OP_WRITE_TS); if (c) { c->ptr0 = (uintptr_t)qp; c->u0 = q; } }
static void VKAPI_CALL _cmdBeginRP(VkCommandBuffer cb, const VkRenderPassBeginInfo *rp, uint32_t sc) { (void)sc; vk_rec_cmd_t *c = _rec(cb, VK_OP_BEGIN_RP); if (c) { c->ptr0 = (uintptr_t)rp->framebuffer; float clr[4] = {0.03f,0.05f,0.11f,1.0f}; if (rp->clearValueCount > 0 && rp->pClearValues) memcpy(clr, rp->pClearValues[0].color.float32, 16); memcpy(c->data, clr, 16); } }
static void VKAPI_CALL _cmdEndRP(VkCommandBuffer cb) { _rec(cb, VK_OP_END_RP); }
static void VKAPI_CALL _cmdBindVB(VkCommandBuffer cb, uint32_t f, uint32_t n, const VkBuffer *bs, const VkDeviceSize *os) { (void)f; vk_rec_cmd_t *c = _rec(cb, VK_OP_BIND_VB); if (c && n > 0) { c->ptr0 = bs[0]->gpu_va + os[0]; c->u0 = (uint32_t)(bs[0]->size - os[0]); } }
static void VKAPI_CALL _cmdBindIB(VkCommandBuffer cb, VkBuffer b, VkDeviceSize off, uint32_t it) { vk_rec_cmd_t *c = _rec(cb, VK_OP_BIND_IB); if (c) { c->ptr0 = b->gpu_va + off; c->u0 = (uint32_t)(b->size - off); c->u1 = it; } }
static void VKAPI_CALL _cmdDraw(VkCommandBuffer cb, uint32_t vc, uint32_t ic, uint32_t fv, uint32_t fi) { (void)fi; vk_rec_cmd_t *c = _rec(cb, VK_OP_DRAW); if (c) { c->u0 = vc; c->u1 = fv; c->u2 = ic ? ic : 1U; } }
static void VKAPI_CALL _cmdDrawIdx(VkCommandBuffer cb, uint32_t ic, uint32_t inst, uint32_t fi, int32_t vo, uint32_t finst) { (void)vo;(void)finst; vk_rec_cmd_t *c = _rec(cb, VK_OP_DRAW_IDX); if (c) { c->u0 = ic; c->u1 = fi; c->u2 = inst ? inst : 1U; } }
static void VKAPI_CALL _cmdDrawIdxInd(VkCommandBuffer cb, VkBuffer b, VkDeviceSize off, uint32_t cnt, uint32_t st) { vk_rec_cmd_t *c = _rec(cb, VK_OP_DRAW_IDX_INDIRECT); if (c && b) { c->ptr0 = b->gpu_va + off; c->u0 = cnt; c->u1 = st ? st : 20U; } }
static void VKAPI_CALL _cmdCopyImgBuf(VkCommandBuffer cb, VkImage im, uint32_t lay, VkBuffer b, uint32_t rc, const VkBufferImageCopy *rs) { (void)lay; vk_rec_cmd_t *c = _rec(cb, VK_OP_COPY_IMG_BUF); if (c && rc > 0) { c->ptr0 = (uintptr_t)im; c->ptr1 = b->gpu_va + rs[0].bufferOffset; c->u0 = rs[0].imageExtent.width; c->u1 = rs[0].imageExtent.height; } }
static void VKAPI_CALL _cmdCopyBufImg(VkCommandBuffer cb, VkBuffer b, VkImage im, uint32_t lay, uint32_t rc, const VkBufferImageCopy *rs) { (void)lay; vk_rec_cmd_t *c = _rec(cb, VK_OP_COPY_BUF_IMG); if (c && rc > 0) { c->ptr0 = b->gpu_va + rs[0].bufferOffset; c->ptr1 = (uintptr_t)im; c->u0 = rs[0].imageExtent.width; c->u1 = rs[0].imageExtent.height; } }
static void VKAPI_CALL _cmdCopyBuf(VkCommandBuffer cb, VkBuffer s, VkBuffer d, uint32_t rc, const VkBufferCopy *rs) { vk_rec_cmd_t *c = _rec(cb, VK_OP_COPY_BUF); if (c && rc > 0) { c->ptr0 = s->gpu_va + rs[0].srcOffset; c->ptr1 = d->gpu_va + rs[0].dstOffset; c->u0 = (uint32_t)rs[0].size; } }
static void VKAPI_CALL _cmdResolve(VkCommandBuffer cb, VkImage s, uint32_t sl, VkImage d, uint32_t dl, uint32_t rc, const VkImageResolve *rs) { (void)sl;(void)dl; vk_rec_cmd_t *c = _rec(cb, VK_OP_RESOLVE_IMG); if (c && rc > 0) { c->ptr0 = (uintptr_t)s; c->ptr1 = (uintptr_t)d; c->u0 = rs[0].extent.width; c->u1 = rs[0].extent.height; } }
static void VKAPI_CALL _cmdBlit(VkCommandBuffer cb, VkImage s, uint32_t sl, VkImage d, uint32_t dl, uint32_t rc, const VkImageBlit *rs, uint32_t flt) { (void)sl;(void)dl;(void)flt; vk_rec_cmd_t *c = _rec(cb, VK_OP_BLIT_IMG); if (c && rc > 0) { c->ptr0 = (uintptr_t)s; c->ptr1 = (uintptr_t)d; c->u0 = (uint32_t)rs[0].dstOffsets[1].x; c->u1 = (uint32_t)rs[0].dstOffsets[1].y; } }
static void VKAPI_CALL _cmdSetCull(VkCommandBuffer cb, VkFlags cm) { vk_rec_cmd_t *c = _rec(cb, VK_OP_SET_CULL); if (c) c->u0 = cm; }
static void VKAPI_CALL _cmdSetDT(VkCommandBuffer cb, VkBool32 en) { vk_rec_cmd_t *c = _rec(cb, VK_OP_SET_DEPTH_TEST); if (c) c->u0 = en; }
static void VKAPI_CALL _cmdSetDW(VkCommandBuffer cb, VkBool32 en) { vk_rec_cmd_t *c = _rec(cb, VK_OP_SET_DEPTH_WRITE); if (c) c->u0 = en; }
static void VKAPI_CALL _cmdSetDO(VkCommandBuffer cb, uint32_t op) { vk_rec_cmd_t *c = _rec(cb, VK_OP_SET_DEPTH_OP); if (c) c->u0 = op; }
static void VKAPI_CALL _cmdNoop(VkCommandBuffer cb) { (void)cb; }

static int _exec_cb(VkDevice dev, VkCommandBuffer cb) {
    VkPipeline pipe = NULL; VkDescriptorSet ds = NULL; VkFramebuffer fb = NULL;
    uint32_t pconst[48] = { 0 }, custom_cb[16][48], dflags = 1U | 4U | 8U, dcmp = 0x201U;
    uint64_t vb_va = 0, ib_va = 0; uint32_t vb_sz = 0, ib_sz = 0, n_objs = 0, n_adv = 0;
    float clear4[4] = { 0, 0, 0, 1 };
    fermi_3d_obj_t objs[16]; fermi_adv_draw_t adraws[16]; int use_adv = 0;
    for (uint32_t i = 0; i < cb->n_cmds; i++) {
        vk_rec_cmd_t *c = &cb->cmds[i];
        if (c->op == VK_OP_BIND_PIPE) { pipe = (VkPipeline)(uintptr_t)c->ptr0; if (pipe && !pipe->is_compute) { dflags = pipe->flags; dcmp = pipe->depth_func; } }
        else if (c->op == VK_OP_BIND_DS) ds = (VkDescriptorSet)(uintptr_t)c->ptr0;
        else if (c->op == VK_OP_PUSH_CONST) memcpy((uint8_t *)pconst + c->u0, c->data, c->u1);
        else if (c->op == VK_OP_SET_CULL) { if (c->u0) dflags |= 1U; else dflags &= ~1U; use_adv = 1; }
        else if (c->op == VK_OP_SET_DEPTH_TEST) { if (c->u0) dflags |= 4U; else dflags &= ~4U; use_adv = 1; }
        else if (c->op == VK_OP_SET_DEPTH_WRITE) { if (c->u0) dflags |= 8U; else dflags &= ~8U; use_adv = 1; }
        else if (c->op == VK_OP_SET_DEPTH_OP) { dcmp = 0x200U + (c->u0 & 7U); use_adv = 1; }
        else if ((c->op == VK_OP_DISPATCH || c->op == VK_OP_DISPATCH_IND) && pipe && pipe->is_compute && ds) {
            uint32_t g[3] = { c->u0, c->u1, c->u2 };
            if (c->op == VK_OP_DISPATCH_IND) fermi_read(dev->gpu, c->ptr0, g, 12);
            uint8_t cb0[96] = { 0 }; for (int b = 0; b < 4; b++) memcpy(cb0 + b * 8, &ds->buf_va[b], 8);
            uint32_t n_elem = g[0] * pipe->local_x; memcpy(cb0 + 0x20, &n_elem, 4); memcpy(cb0 + 0x24, pconst, 28);
            if (fermi_launch(dev->gpu, pipe->code_off, g[0], g[1] ? g[1] : 1U, g[2] ? g[2] : 1U, pipe->local_x, pipe->local_y, pipe->local_z, pipe->gpr, 256U, cb0, 64, 0, NULL) != 0) return -1;
        } else if (c->op == VK_OP_RESET_QP) {
            vk_fermi_exec_reset_qp((void *)(uintptr_t)c->ptr0, c->u0, c->u1);
        } else if (c->op == VK_OP_WRITE_TS) {
            vk_fermi_exec_write_ts(dev, (void *)(uintptr_t)c->ptr0, c->u0);
        } else if (c->op == VK_OP_BEGIN_RP) {
            fb = (VkFramebuffer)(uintptr_t)c->ptr0; memcpy(clear4, c->data, 16);
            n_objs = 0; n_adv = 0; use_adv = (fb && (fb->is_shadow_fb || fb->msaa4));
            if (vk_fermi_ensure_3d(dev, fb->width, fb->height) != 0) return -1;
        } else if (c->op == VK_OP_BIND_VB) { vb_va = c->ptr0; vb_sz = c->u0; }
        else if (c->op == VK_OP_BIND_IB) { ib_va = c->ptr0; ib_sz = c->u0; }
        else if ((c->op == VK_OP_DRAW_IDX || c->op == VK_OP_DRAW) && pipe && pipe->has_custom_gfx && n_adv < 16) {
            memcpy(custom_cb[n_adv], pconst, sizeof(pconst));
            if (pipe->is_adv || (ds && (ds->has_ubo || ds->has_img)) || c->u2 > 1U) use_adv = 1;
            vk_fermi_fill_adv_draw(dev, &adraws[n_adv], pipe, ds, custom_cb[n_adv], vb_va, vb_sz, ib_va, ib_sz,
                                   c->op == VK_OP_DRAW_IDX ? c->u0 : 0, c->op == VK_OP_DRAW_IDX ? c->u1 : 0, c->u2,
                                   c->op == VK_OP_DRAW ? c->u1 : 0, c->op == VK_OP_DRAW ? c->u0 : 0, dflags, dcmp);
            n_adv++;
        } else if (c->op == VK_OP_DRAW_IDX_INDIRECT && pipe && pipe->has_custom_gfx) {
            use_adv = 1;
            for (uint32_t k = 0; k < c->u0 && n_adv < 16; k++) {
                VkDrawIndexedIndirectCommand icmd; memset(&icmd, 0, sizeof(icmd));
                if (fermi_read(dev->gpu, c->ptr0 + (uint64_t)k * c->u1, &icmd, sizeof(icmd)) != 0) return -1;
                memcpy(custom_cb[n_adv], pconst, sizeof(pconst));
                vk_fermi_fill_adv_draw(dev, &adraws[n_adv], pipe, ds, custom_cb[n_adv], vb_va, vb_sz, ib_va, ib_sz,
                                       icmd.indexCount, icmd.firstIndex, icmd.instanceCount, 0, 0, dflags, dcmp);
                n_adv++;
            }
        } else if (c->op == VK_OP_DRAW_IDX && n_objs < 16) {
            fermi_3d_obj_t *o = &objs[n_objs++]; memset(o, 0, sizeof(*o));
            o->mesh = (fermi_mesh_t){ vb_va, vb_sz, ib_va, ib_sz, c->u0 };
            memcpy(o->mvp, pconst, 64); memcpy(o->model, pconst + 16, 64);
            o->ambient = 0.18f; o->diffuse = 0.82f; o->specular = 0.85f; o->alpha = 1.0f; o->tex_slot = dev->default_tex; o->flags = 1 | 4 | 8;
        } else if (c->op == VK_OP_END_RP && fb && dev->st3d_ready) {
            int rc = 0;
            if (n_adv > 0 && use_adv) rc = vk_fermi_exec_adv_rp(dev, fb, clear4, adraws, n_adv);
            else if (n_adv > 0) {
                fermi_3d_draw_t leg[16]; for (uint32_t k = 0; k < n_adv; k++) leg[k] = adraws[k].base;
                rc = fermi_3d_render_custom(dev->gpu, &dev->st3d, leg, n_adv, clear4, 0x3D, 1, NULL);
                if (rc == 0 && fb->color_img && fb->color_img->gpu_va)
                    rc = fermi_dma_copy(dev->gpu, dev->st3d.fb_va, fb->color_img->gpu_va, (size_t)fb->width * fb->height * 4U, 0, NULL);
            } else {
                float lt[3] = { 0.45f, 0.72f, 0.53f }, cm[3] = { 0.0f, 1.3f, 3.6f };
                rc = fermi_3d_render(dev->gpu, &dev->st3d, objs, n_objs, lt, cm, clear4, 1, NULL);
                if (rc == 0 && fb->color_img && fb->color_img->gpu_va)
                    rc = fermi_dma_copy(dev->gpu, dev->st3d.fb_va, fb->color_img->gpu_va, (size_t)fb->width * fb->height * 4U, 0, NULL);
            }
            if (rc != 0) return -1;
        } else if (c->op == VK_OP_RESOLVE_IMG) {
            if (vk_fermi_exec_resolve(dev, (VkImage)(uintptr_t)c->ptr0, (VkImage)(uintptr_t)c->ptr1, c->u0, c->u1) != 0) return -1;
        } else if (c->op == VK_OP_BLIT_IMG) {
            if (vk_fermi_exec_blit(dev, (VkImage)(uintptr_t)c->ptr0, (VkImage)(uintptr_t)c->ptr1, c->u0, c->u1) != 0) return -1;
        } else if (c->op == VK_OP_COPY_IMG_BUF) {
            VkImage im = (VkImage)(uintptr_t)c->ptr0; uint64_t src = (im && im->gpu_va) ? im->gpu_va : dev->st3d.fb_va;
            if (fermi_dma_copy(dev->gpu, src, c->ptr1, (size_t)c->u0 * c->u1 * 4U, 0, NULL) != 0) return -1;
        } else if (c->op == VK_OP_COPY_BUF) {
            if (fermi_dma_copy(dev->gpu, c->ptr0, c->ptr1, c->u0, 0, NULL) != 0) return -1;
        } else if (c->op == VK_OP_COPY_BUF_IMG) {
            if (vk_fermi_upload_buf_img(dev, c->ptr0, (VkImage)(uintptr_t)c->ptr1, c->u0, c->u1) != 0) return -1;
        }
    }
    return 0;
}

static VkResult VKAPI_CALL _qSubmit(VkQueue q, uint32_t cnt, const VkSubmitInfo *subs, VkFence f) {
    for (uint32_t i = 0; i < cnt; i++)
        for (uint32_t j = 0; j < subs[i].commandBufferCount; j++)
            if (_exec_cb(q->dev, subs[i].pCommandBuffers[j]) != 0) return VK_ERROR_DEVICE_LOST;
    if (f) f->signaled = 1;
    return VK_SUCCESS;
}
static VkResult VKAPI_CALL _qWaitIdle(VkQueue q) { return fermi_sync(q->dev->gpu, NULL, NULL) == 0 ? VK_SUCCESS : VK_ERROR_DEVICE_LOST; }
static VkResult VKAPI_CALL _devWaitIdle(VkDevice d) { return fermi_sync(d->gpu, NULL, NULL) == 0 ? VK_SUCCESS : VK_ERROR_DEVICE_LOST; }

PFN_vkVoidFunction vk_fermi_lookup_device(const char *n) {
    static const struct { const char *k; PFN_vkVoidFunction fn; } tbl[] = {
        {"vkAllocateMemory", (PFN_vkVoidFunction)vk_fermi_AllocMem}, {"vkFreeMemory", (PFN_vkVoidFunction)vk_fermi_FreeMem},
        {"vkMapMemory", (PFN_vkVoidFunction)vk_fermi_MapMem}, {"vkUnmapMemory", (PFN_vkVoidFunction)vk_fermi_UnmapMem},
        {"vkCreateBuffer", (PFN_vkVoidFunction)vk_fermi_CreateBuf}, {"vkDestroyBuffer", (PFN_vkVoidFunction)vk_fermi_DestroyBuf},
        {"vkGetBufferMemoryRequirements", (PFN_vkVoidFunction)vk_fermi_GetBufReq}, {"vkBindBufferMemory", (PFN_vkVoidFunction)vk_fermi_BindBuf},
        {"vkCreateImage", (PFN_vkVoidFunction)vk_fermi_CreateImg}, {"vkDestroyImage", (PFN_vkVoidFunction)vk_fermi_DestroyImg},
        {"vkGetImageMemoryRequirements", (PFN_vkVoidFunction)vk_fermi_GetImgReq}, {"vkBindImageMemory", (PFN_vkVoidFunction)vk_fermi_BindImg},
        {"vkCreateImageView", (PFN_vkVoidFunction)vk_fermi_CreateImgView}, {"vkDestroyImageView", (PFN_vkVoidFunction)vk_fermi_DestroyImgView},
        {"vkCreateShaderModule", (PFN_vkVoidFunction)vk_fermi_CreateShader}, {"vkDestroyShaderModule", (PFN_vkVoidFunction)vk_fermi_DestroyShader},
        {"vkCreateDescriptorSetLayout", (PFN_vkVoidFunction)vk_fermi_CreateStubObj}, {"vkDestroyDescriptorSetLayout", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateDescriptorPool", (PFN_vkVoidFunction)vk_fermi_CreateStubObj}, {"vkDestroyDescriptorPool", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkAllocateDescriptorSets", (PFN_vkVoidFunction)vk_fermi_AllocDS}, {"vkUpdateDescriptorSets", (PFN_vkVoidFunction)vk_fermi_UpdateDS},
        {"vkCreatePipelineLayout", (PFN_vkVoidFunction)vk_fermi_CreateStubObj}, {"vkDestroyPipelineLayout", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateRenderPass", (PFN_vkVoidFunction)vk_fermi_CreateRP}, {"vkDestroyRenderPass", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateFramebuffer", (PFN_vkVoidFunction)vk_fermi_CreateFB}, {"vkDestroyFramebuffer", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateFence", (PFN_vkVoidFunction)vk_fermi_CreateStubObj}, {"vkDestroyFence", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkWaitForFences", (PFN_vkVoidFunction)vk_fermi_WaitFences}, {"vkResetFences", (PFN_vkVoidFunction)vk_fermi_ResetFences},
        {"vkCreateSemaphore", (PFN_vkVoidFunction)vk_fermi_CreateStubObj}, {"vkDestroySemaphore", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateSampler", (PFN_vkVoidFunction)vk_fermi_CreateSampler}, {"vkDestroySampler", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkCreateComputePipelines", (PFN_vkVoidFunction)vk_fermi_CreateCompPipe}, {"vkCreateGraphicsPipelines", (PFN_vkVoidFunction)vk_fermi_CreateGfxPipe},
        {"vkDestroyPipeline", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj}, {"vkCreateCommandPool", (PFN_vkVoidFunction)vk_fermi_CreateStubObj},
        {"vkDestroyCommandPool", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj}, {"vkAllocateCommandBuffers", (PFN_vkVoidFunction)_allocCB},
        {"vkFreeCommandBuffers", (PFN_vkVoidFunction)_freeCB}, {"vkBeginCommandBuffer", (PFN_vkVoidFunction)_beginCB},
        {"vkEndCommandBuffer", (PFN_vkVoidFunction)_endCB}, {"vkCmdBindPipeline", (PFN_vkVoidFunction)_cmdBindPipe},
        {"vkCmdBindDescriptorSets", (PFN_vkVoidFunction)_cmdBindDS}, {"vkCmdPushConstants", (PFN_vkVoidFunction)_cmdPushConst},
        {"vkCmdDispatch", (PFN_vkVoidFunction)_cmdDispatch}, {"vkCmdDispatchIndirect", (PFN_vkVoidFunction)_cmdDispatchInd},
        {"vkCmdResetQueryPool", (PFN_vkVoidFunction)_cmdResetQP}, {"vkCmdWriteTimestamp", (PFN_vkVoidFunction)_cmdWriteTS},
        {"vkCmdBeginQuery", (PFN_vkVoidFunction)_cmdNoop}, {"vkCmdEndQuery", (PFN_vkVoidFunction)_cmdNoop},
        {"vkCmdBeginRenderPass", (PFN_vkVoidFunction)_cmdBeginRP},
        {"vkCmdEndRenderPass", (PFN_vkVoidFunction)_cmdEndRP}, {"vkCmdBindVertexBuffers", (PFN_vkVoidFunction)_cmdBindVB},
        {"vkCmdBindIndexBuffer", (PFN_vkVoidFunction)_cmdBindIB}, {"vkCmdDraw", (PFN_vkVoidFunction)_cmdDraw},
        {"vkCmdDrawIndexed", (PFN_vkVoidFunction)_cmdDrawIdx}, {"vkCmdDrawIndexedIndirect", (PFN_vkVoidFunction)_cmdDrawIdxInd},
        {"vkCmdResolveImage", (PFN_vkVoidFunction)_cmdResolve}, {"vkCmdBlitImage", (PFN_vkVoidFunction)_cmdBlit},
        {"vkCmdCopyImageToBuffer", (PFN_vkVoidFunction)_cmdCopyImgBuf}, {"vkCmdCopyBufferToImage", (PFN_vkVoidFunction)_cmdCopyBufImg},
        {"vkCmdCopyBuffer", (PFN_vkVoidFunction)_cmdCopyBuf}, {"vkCmdSetViewport", (PFN_vkVoidFunction)_cmdNoop},
        {"vkCmdSetScissor", (PFN_vkVoidFunction)_cmdNoop}, {"vkCmdPipelineBarrier", (PFN_vkVoidFunction)_cmdNoop},
        {"vkCmdSetCullModeEXT", (PFN_vkVoidFunction)_cmdSetCull}, {"vkCmdSetDepthTestEnableEXT", (PFN_vkVoidFunction)_cmdSetDT},
        {"vkCmdSetDepthWriteEnableEXT", (PFN_vkVoidFunction)_cmdSetDW}, {"vkCmdSetDepthCompareOpEXT", (PFN_vkVoidFunction)_cmdSetDO},
        {"vkQueueSubmit", (PFN_vkVoidFunction)_qSubmit}, {"vkQueueWaitIdle", (PFN_vkVoidFunction)_qWaitIdle},
        {"vkDeviceWaitIdle", (PFN_vkVoidFunction)_devWaitIdle},
    };
    for (size_t i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++) if (strcmp(n, tbl[i].k) == 0) return tbl[i].fn;
    PFN_vkVoidFunction g = vk_fermi_lookup_game_dev(n);
    if (!g) g = vk_fermi_lookup_dxvk_dev(n);
    return g ? g : vk_fermi_lookup_wsi_dev(n);
}

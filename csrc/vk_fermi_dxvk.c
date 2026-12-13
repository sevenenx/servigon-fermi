/* vk_fermi_dxvk.c - DXVK/Proton Vulkan 1.1+ Extensions, Templates, Queries, Cache & ExtMem */
#define _POSIX_C_SOURCE 200809L
#include "vk_fermi_internal.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct { uint32_t binding, arrayElem, count, type; size_t offset, stride; } vk_dut_ent_t;
struct VkDescriptorUpdateTemplate_T { uint32_t n; vk_dut_ent_t e[16]; };
struct VkQueryPool_T { uint32_t qtype, cnt; uint64_t val[64]; };
struct VkPipelineCache_T { uint8_t hdr[32]; uint32_t entries; };

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; uint32_t entryCount;
    const vk_dut_ent_t *pEntries; uint32_t tmplType; VkDescriptorSetLayout dsl;
} vk_dut_ci_t;
typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; uint32_t queryType, queryCount, stats;
} vk_qp_ci_t;
typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; size_t initialDataSize; const void *pInitialData;
} vk_pc_ci_t;
typedef struct { int32_t sType; const void *pNext; VkBuffer buffer; } vk_bmr2_i_t;
typedef struct { int32_t sType; const void *pNext; VkImage image; } vk_imr2_i_t;
typedef struct { int32_t sType; const void *pNext; VkMemoryRequirements req; } vk_mr2_t;
typedef struct { int32_t sType; const void *pNext; VkBuffer buffer; VkDeviceMemory mem; VkDeviceSize off; } vk_bbm2_t;
typedef struct { int32_t sType; const void *pNext; VkImage image; VkDeviceMemory mem; VkDeviceSize off; } vk_bim2_t;
typedef struct { int32_t sType; const void *pNext; VkDeviceMemory mem; uint32_t handleType; } vk_gfd_i_t;

VkResult vk_fermi_enum_inst_ext(uint32_t *cnt, VkExtensionProperties *p) {
    static const VkExtensionProperties exts[] = {
        { "VK_KHR_surface", 25 }, { "VK_KHR_wayland_surface", 6 }, { "VK_KHR_xlib_surface", 6 },
        { "VK_KHR_xcb_surface", 6 }, { "VK_KHR_get_physical_device_properties2", 2 },
        { "VK_KHR_external_memory_capabilities", 1 }
    };
    uint32_t tot = (uint32_t)(sizeof(exts) / sizeof(exts[0]));
    if (!p) { *cnt = tot; return VK_SUCCESS; }
    uint32_t n = *cnt < tot ? *cnt : tot;
    memcpy(p, exts, n * sizeof(exts[0])); *cnt = n;
    return n < tot ? VK_INCOMPLETE : VK_SUCCESS;
}

VkResult vk_fermi_enum_dev_ext(uint32_t *cnt, VkExtensionProperties *p) {
    static const VkExtensionProperties exts[] = {
        { "VK_KHR_swapchain", 70 }, { "VK_KHR_maintenance1", 2 }, { "VK_KHR_maintenance2", 1 },
        { "VK_KHR_maintenance3", 1 }, { "VK_KHR_descriptor_update_template", 1 },
        { "VK_KHR_push_descriptor", 2 }, { "VK_KHR_dedicated_allocation", 3 },
        { "VK_KHR_get_memory_requirements2", 1 }, { "VK_KHR_bind_memory2", 1 },
        { "VK_KHR_image_format_list", 1 }, { "VK_KHR_external_memory", 1 },
        { "VK_KHR_external_memory_fd", 1 }, { "VK_EXT_external_memory_dma_buf", 1 },
        { "VK_EXT_vertex_attribute_divisor", 3 }, { "VK_EXT_extended_dynamic_state", 1 },
        { "VK_EXT_transform_feedback", 1 }
    };
    uint32_t tot = (uint32_t)(sizeof(exts) / sizeof(exts[0]));
    if (!p) { *cnt = tot; return VK_SUCCESS; }
    uint32_t n = *cnt < tot ? *cnt : tot;
    memcpy(p, exts, n * sizeof(exts[0])); *cnt = n;
    return n < tot ? VK_INCOMPLETE : VK_SUCCESS;
}

static VkResult VKAPI_CALL _createDUT(VkDevice d, const vk_dut_ci_t *ci, const void *a, void **out) {
    (void)d; (void)a;
    struct VkDescriptorUpdateTemplate_T *t = (struct VkDescriptorUpdateTemplate_T *)calloc(1, sizeof(*t));
    if (!t) return VK_ERROR_OUT_OF_HOST_MEMORY;
    uint32_t n = (ci && ci->entryCount < 16U) ? ci->entryCount : (ci ? 16U : 0U);
    t->n = n; if (n && ci->pEntries) memcpy(t->e, ci->pEntries, n * sizeof(vk_dut_ent_t));
    *out = t; return VK_SUCCESS;
}
static void VKAPI_CALL _updateDSWithTmpl(VkDevice d, VkDescriptorSet ds, void *tmpl, const void *data) {
    struct VkDescriptorUpdateTemplate_T *t = (struct VkDescriptorUpdateTemplate_T *)tmpl;
    if (!ds || !t || !data) return;
    for (uint32_t i = 0; i < t->n; i++) {
        const uint8_t *p = (const uint8_t *)data + t->e[i].offset;
        VkWriteDescriptorSet w; memset(&w, 0, sizeof(w));
        w.dstSet = ds; w.dstBinding = t->e[i].binding; w.descriptorCount = 1; w.descriptorType = t->e[i].type;
        if (t->e[i].type <= 3U) w.pImageInfo = (const VkDescriptorImageInfo *)p;
        else w.pBufferInfo = (const VkDescriptorBufferInfo *)p;
        vk_fermi_UpdateDS(d, 1, &w, 0, NULL);
    }
}

static VkResult VKAPI_CALL _createQP(VkDevice d, const vk_qp_ci_t *ci, const void *a, void **out) {
    (void)d; (void)a;
    struct VkQueryPool_T *q = (struct VkQueryPool_T *)calloc(1, sizeof(*q));
    if (!q) return VK_ERROR_OUT_OF_HOST_MEMORY;
    q->qtype = ci ? ci->queryType : 2U; q->cnt = (ci && ci->queryCount < 64U) ? ci->queryCount : 64U;
    *out = q; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _getQPRes(VkDevice d, void *qp, uint32_t first, uint32_t cnt, size_t sz,
                                     void *data, VkDeviceSize stride, VkFlags fl) {
    (void)d; (void)sz; struct VkQueryPool_T *q = (struct VkQueryPool_T *)qp;
    if (!q || !data) return VK_SUCCESS;
    int is64 = (fl & 1U) != 0, avail = (fl & 4U) != 0;
    size_t st = stride ? (size_t)stride : (size_t)(is64 ? 8U : 4U) * (avail ? 2U : 1U);
    for (uint32_t i = 0; i < cnt && first + i < q->cnt; i++) {
        uint8_t *dst = (uint8_t *)data + (size_t)i * st; uint64_t v = q->val[first + i];
        if (is64) { memcpy(dst, &v, 8); if (avail) { uint64_t a = 1; memcpy(dst + 8, &a, 8); } }
        else { uint32_t v32 = (uint32_t)v; memcpy(dst, &v32, 4); if (avail) { uint32_t a = 1; memcpy(dst + 4, &a, 4); } }
    }
    return VK_SUCCESS;
}
void vk_fermi_exec_write_ts(VkDevice dev, void *qp, uint32_t qidx) {
    struct VkQueryPool_T *q = (struct VkQueryPool_T *)qp;
    if (!q || qidx >= q->cnt) return;
    uint64_t ptimer = 0;
    if (fermi_sync(dev->gpu, &ptimer, NULL) != 0 || ptimer == 0) {
        struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
        ptimer = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
    } else {
        struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
        ptimer = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec + ptimer;
    }
    q->val[qidx] = ptimer;
}
void vk_fermi_exec_reset_qp(void *qp, uint32_t first, uint32_t cnt) {
    struct VkQueryPool_T *q = (struct VkQueryPool_T *)qp;
    if (!q) return;
    for (uint32_t i = 0; i < cnt && first + i < q->cnt; i++) q->val[first + i] = 0;
}

static VkResult VKAPI_CALL _createPC(VkDevice d, const vk_pc_ci_t *ci, const void *a, VkPipelineCache *out) {
    (void)d; (void)a;
    struct VkPipelineCache_T *pc = (struct VkPipelineCache_T *)calloc(1, sizeof(*pc));
    if (!pc) return VK_ERROR_OUT_OF_HOST_MEMORY;
    uint32_t h[4] = { 32U, 1U, 0x10DEU, 0x0DEFU }; memcpy(pc->hdr, h, 16);
    memcpy(pc->hdr + 16, "FERMI_SM21_V40__", 16); pc->entries = 1U;
    if (ci && ci->initialDataSize >= 36U && ci->pInitialData && memcmp((const uint8_t *)ci->pInitialData + 16, "FERMI_SM21_V40__", 16) == 0)
        memcpy(&pc->entries, (const uint8_t *)ci->pInitialData + 32, 4);
    *out = pc; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _getPCData(VkDevice d, VkPipelineCache pc, size_t *sz, void *data) {
    (void)d; if (!pc || !sz) return VK_SUCCESS;
    size_t need = sizeof(*pc);
    if (!data) { *sz = need; return VK_SUCCESS; }
    size_t cp = *sz < need ? *sz : need; memcpy(data, pc, cp); *sz = cp;
    return cp < need ? VK_INCOMPLETE : VK_SUCCESS;
}
static VkResult VKAPI_CALL _mergePC(VkDevice d, VkPipelineCache dst, uint32_t n, const VkPipelineCache *src) {
    (void)d; for (uint32_t i = 0; dst && src && i < n; i++) if (src[i]) dst->entries += src[i]->entries;
    return VK_SUCCESS;
}

static void VKAPI_CALL _getBMR2(VkDevice d, const vk_bmr2_i_t *i, vk_mr2_t *o) { vk_fermi_GetBufReq(d, i->buffer, &o->req); }
static void VKAPI_CALL _getIMR2(VkDevice d, const vk_imr2_i_t *i, vk_mr2_t *o) { vk_fermi_GetImgReq(d, i->image, &o->req); }
static VkResult VKAPI_CALL _bindBM2(VkDevice d, uint32_t n, const vk_bbm2_t *is) {
    for (uint32_t i = 0; i < n; i++) { vk_fermi_BindBuf(d, is[i].buffer, is[i].mem, is[i].off); }
    return VK_SUCCESS;
}
static VkResult VKAPI_CALL _bindIM2(VkDevice d, uint32_t n, const vk_bim2_t *is) {
    for (uint32_t i = 0; i < n; i++) { vk_fermi_BindImg(d, is[i].image, is[i].mem, is[i].off); }
    return VK_SUCCESS;
}
static VkResult VKAPI_CALL _getMemFd(VkDevice d, const vk_gfd_i_t *i, int *fd) {
    (void)d; if (!i || !i->mem || !fd) return VK_ERROR_INITIALIZATION_FAILED;
    *fd = (i->mem->is_gtt && i->mem->gtt.dmabuf_fd >= 0) ? dup(i->mem->gtt.dmabuf_fd) : -1;
    return (*fd >= 0) ? VK_SUCCESS : VK_ERROR_FEATURE_NOT_PRESENT;
}
static VkResult VKAPI_CALL _getFenceSt(VkDevice d, VkFence f) { (void)d; return (f && f->signaled) ? VK_SUCCESS : 1; }
static void VKAPI_CALL _cmdPushDS(VkCommandBuffer cb, uint32_t bp, VkPipelineLayout l, uint32_t set, uint32_t wc, const VkWriteDescriptorSet *ws) {
    (void)cb; (void)bp; (void)l; (void)set; (void)wc; (void)ws;
}

PFN_vkVoidFunction vk_fermi_lookup_dxvk_dev(const char *n) {
    static const struct { const char *k; PFN_vkVoidFunction fn; } tbl[] = {
        {"vkCreateDescriptorUpdateTemplate", (PFN_vkVoidFunction)_createDUT},
        {"vkCreateDescriptorUpdateTemplateKHR", (PFN_vkVoidFunction)_createDUT},
        {"vkDestroyDescriptorUpdateTemplate", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkDestroyDescriptorUpdateTemplateKHR", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkUpdateDescriptorSetWithTemplate", (PFN_vkVoidFunction)_updateDSWithTmpl},
        {"vkUpdateDescriptorSetWithTemplateKHR", (PFN_vkVoidFunction)_updateDSWithTmpl},
        {"vkCreateQueryPool", (PFN_vkVoidFunction)_createQP}, {"vkDestroyQueryPool", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkGetQueryPoolResults", (PFN_vkVoidFunction)_getQPRes},
        {"vkCreatePipelineCache", (PFN_vkVoidFunction)_createPC}, {"vkDestroyPipelineCache", (PFN_vkVoidFunction)vk_fermi_DestroyStubObj},
        {"vkGetPipelineCacheData", (PFN_vkVoidFunction)_getPCData}, {"vkMergePipelineCaches", (PFN_vkVoidFunction)_mergePC},
        {"vkGetBufferMemoryRequirements2", (PFN_vkVoidFunction)_getBMR2}, {"vkGetBufferMemoryRequirements2KHR", (PFN_vkVoidFunction)_getBMR2},
        {"vkGetImageMemoryRequirements2", (PFN_vkVoidFunction)_getIMR2}, {"vkGetImageMemoryRequirements2KHR", (PFN_vkVoidFunction)_getIMR2},
        {"vkBindBufferMemory2", (PFN_vkVoidFunction)_bindBM2}, {"vkBindBufferMemory2KHR", (PFN_vkVoidFunction)_bindBM2},
        {"vkBindImageMemory2", (PFN_vkVoidFunction)_bindIM2}, {"vkBindImageMemory2KHR", (PFN_vkVoidFunction)_bindIM2},
        {"vkGetMemoryFdKHR", (PFN_vkVoidFunction)_getMemFd}, {"vkGetFenceStatus", (PFN_vkVoidFunction)_getFenceSt},
        {"vkCmdPushDescriptorSetKHR", (PFN_vkVoidFunction)_cmdPushDS},
    };
    for (size_t i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++) if (strcmp(n, tbl[i].k) == 0) return tbl[i].fn;
    return NULL;
}

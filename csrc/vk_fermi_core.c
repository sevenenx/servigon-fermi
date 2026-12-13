/* vk_fermi_core.c - Khronos Vulkan 1.1+ WSI ICD Entry Points, Instance & Device */
#include "vk_fermi_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static VkResult VKAPI_CALL _vkEnumInstVer(uint32_t *ver) {
    if (ver) *ver = VK_MAKE_VERSION(1, 1, 0);
    return VK_SUCCESS;
}

static VkResult VKAPI_CALL _vkEnumInstExt(const char *layer, uint32_t *cnt, VkExtensionProperties *p) {
    (void)layer; return vk_fermi_enum_inst_ext(cnt, p);
}

static VkResult VKAPI_CALL _vkCreateInstance(const void *ci, const void *alloc, VkInstance *out) {
    (void)ci; (void)alloc;
    VkInstance inst = (VkInstance)calloc(1, sizeof(*inst));
    VkPhysicalDevice pd = (VkPhysicalDevice)calloc(1, sizeof(*pd));
    if (!inst || !pd) { free(inst); free(pd); return VK_ERROR_OUT_OF_HOST_MEMORY; }
    inst->loader_magic = VK_ICD_LOADER_MAGIC; pd->loader_magic = VK_ICD_LOADER_MAGIC;
    inst->phys = pd; pd->inst = inst; *out = inst;
    return VK_SUCCESS;
}

static void VKAPI_CALL _vkDestroyInstance(VkInstance inst, const void *alloc) {
    (void)alloc; if (!inst) return; free(inst->phys); free(inst);
}

static VkResult VKAPI_CALL _vkEnumPhysDevs(VkInstance inst, uint32_t *cnt, VkPhysicalDevice *pds) {
    if (!pds) { *cnt = 1; return VK_SUCCESS; }
    if (*cnt == 0) return VK_INCOMPLETE;
    pds[0] = inst->phys; *cnt = 1; return VK_SUCCESS;
}

static void VKAPI_CALL _vkGetPhysProps(VkPhysicalDevice pd, VkPhysicalDeviceProperties *p) {
    (void)pd; memset(p, 0, sizeof(*p));
    p->apiVersion = VK_MAKE_VERSION(1, 1, 0); p->driverVersion = VK_MAKE_VERSION(4, 0, 0);
    p->vendorID = 0x10DE; p->deviceID = 0x0DEF; p->deviceType = 2; /* DISCRETE_GPU */
    snprintf(p->deviceName, sizeof(p->deviceName), "Fermi-Servigon GF108M (NVS 5400M)");
    memcpy(p->pipelineCacheUUID, "FERMI_SM21_V40__", 16);
    uint32_t lim = 4096, ms = 5U; /* 1x | 4x MSAA */
    memcpy(p->limits, &lim, 4); memcpy(p->limits + 4, &lim, 4); memcpy(p->limits + 12, &lim, 4);
    memcpy(p->limits + 412, &ms, 4); memcpy(p->limits + 416, &ms, 4);
}
static void VKAPI_CALL _vkGetPhysProps2(VkPhysicalDevice pd, void *p2) {
    _vkGetPhysProps(pd, (VkPhysicalDeviceProperties *)((uint8_t *)p2 + 16));
}
static void VKAPI_CALL _vkGetPhysFeats(VkPhysicalDevice pd, void *feats) {
    (void)pd; memset(feats, 0, 220);
    uint32_t *f = (uint32_t *)feats;
    f[4] = 1; f[11] = 1; f[14] = 1; f[19] = 1; f[24] = 1; /* independentBlend, multiDrawIndirect, fillModeNonSolid, samplerAnisotropy, textureCompressionBC */
}
static void VKAPI_CALL _vkGetPhysFeats2(VkPhysicalDevice pd, void *f2) {
    _vkGetPhysFeats(pd, (uint8_t *)f2 + 16);
}

static void VKAPI_CALL _vkGetPhysMemProps(VkPhysicalDevice pd, VkPhysicalDeviceMemoryProperties *m) {
    (void)pd; memset(m, 0, sizeof(*m));
    m->memoryHeapCount = 1; m->memoryHeaps[0].size = FERMI_TOTAL_VRAM; m->memoryHeaps[0].flags = 1;
    m->memoryTypeCount = 1; m->memoryTypes[0].propertyFlags = 1 | 2 | 4; m->memoryTypes[0].heapIndex = 0;
    if (access("/dev/fermi0", R_OK | W_OK) == 0) {
        m->memoryHeapCount = 2; m->memoryHeaps[1].size = FERMI_GTT_BYTES; m->memoryHeaps[1].flags = 0;
        m->memoryTypeCount = 2; m->memoryTypes[1].propertyFlags = 2 | 4 | 8; m->memoryTypes[1].heapIndex = 1;
    }
}
static void VKAPI_CALL _vkGetPhysMemProps2(VkPhysicalDevice pd, void *m2) {
    _vkGetPhysMemProps(pd, (VkPhysicalDeviceMemoryProperties *)((uint8_t *)m2 + 16));
}

static void VKAPI_CALL _vkGetQueueFamProps(VkPhysicalDevice pd, uint32_t *cnt, VkQueueFamilyProperties *props) {
    (void)pd;
    if (!props) { *cnt = 1; return; }
    if (*cnt >= 1) {
        memset(&props[0], 0, sizeof(props[0]));
        props[0].queueFlags = 1 | 2 | 4; props[0].queueCount = 1;
        props[0].timestampValidBits = 64; props[0].minImageTransferGranularity = (VkExtent3D){ 1, 1, 1 };
        *cnt = 1;
    }
}
static void VKAPI_CALL _vkGetQueueFamProps2(VkPhysicalDevice pd, uint32_t *cnt, void *p2) {
    if (!p2) { *cnt = 1; return; }
    if (*cnt >= 1) _vkGetQueueFamProps(pd, cnt, (VkQueueFamilyProperties *)((uint8_t *)p2 + 16));
}

static void VKAPI_CALL _vkGetPhysFmtProps(VkPhysicalDevice pd, uint32_t fmt, uint32_t *props) {
    (void)pd; (void)fmt; if (props) { props[0] = 0x1FFFU; props[1] = 0x1FFFU; props[2] = 0x1FFFU; }
}
static VkResult VKAPI_CALL _vkGetPhysImgFmtProps(VkPhysicalDevice pd, uint32_t f, uint32_t t,
                                                 uint32_t ti, uint32_t u, uint32_t fl, uint32_t *o) {
    (void)pd; (void)f; (void)t; (void)ti; (void)u; (void)fl;
    if (o) { o[0] = 4096; o[1] = 4096; o[2] = 256; o[3] = 13; o[4] = 1; o[5] = 1; o[6] = 0; o[7] = 16; }
    return VK_SUCCESS;
}
static void VKAPI_CALL _vkGetPhysSparseProps(VkPhysicalDevice pd, uint32_t f, uint32_t t, uint32_t s,
                                             uint32_t u, uint32_t ti, uint32_t *cnt, void *p) {
    (void)pd; (void)f; (void)t; (void)s; (void)u; (void)ti; (void)p; if (cnt) *cnt = 0;
}

static VkResult VKAPI_CALL _vkEnumDevExt(VkPhysicalDevice pd, const char *l, uint32_t *c, VkExtensionProperties *p) {
    (void)pd; (void)l; return vk_fermi_enum_dev_ext(c, p);
}
static VkResult VKAPI_CALL _vkEnumZero(VkPhysicalDevice pd, uint32_t *c, void *p) {
    (void)pd; (void)p; if (c) *c = 0; return VK_SUCCESS;
}

static VkResult VKAPI_CALL _vkCreateDevice(VkPhysicalDevice pd, const void *ci, const void *alloc, VkDevice *out) {
    (void)pd; (void)ci; (void)alloc;
    const char *sock = getenv("FERMI_SOCK");
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    if (!gpu) return VK_ERROR_INITIALIZATION_FAILED;
    fermi_boost(gpu, 2U); /* Auto-PowerMizer */
    fermi_bl_reset();
    VkDevice dev = (VkDevice)calloc(1, sizeof(*dev));
    VkQueue q = (VkQueue)calloc(1, sizeof(*q));
    if (!dev || !q) { free(dev); free(q); fermi_close(gpu); return VK_ERROR_OUT_OF_HOST_MEMORY; }
    dev->loader_magic = VK_ICD_LOADER_MAGIC; q->loader_magic = VK_ICD_LOADER_MAGIC;
    dev->gpu = gpu; dev->queue = q; q->dev = dev;
    const char *sdir = getenv("FERMI_SHADER_DIR");
    snprintf(dev->shader_dir, sizeof(dev->shader_dir), "%s",
             sdir ? sdir : FERMI_DEFAULT_DIST_DIR);
    *out = dev; return VK_SUCCESS;
}
static void VKAPI_CALL _vkDestroyDevice(VkDevice dev, const void *alloc) {
    (void)alloc; if (!dev) return; free(dev->queue); fermi_close(dev->gpu); free(dev);
}
static void VKAPI_CALL _vkGetDeviceQueue(VkDevice dev, uint32_t qf, uint32_t qi, VkQueue *out) {
    (void)qf; (void)qi; *out = dev->queue;
}
static PFN_vkVoidFunction VKAPI_CALL _vkGetDeviceProcAddr(VkDevice dev, const char *name) {
    (void)dev; if (!name) return NULL;
    if (strcmp(name, "vkGetDeviceProcAddr") == 0) return (PFN_vkVoidFunction)_vkGetDeviceProcAddr;
    if (strcmp(name, "vkDestroyDevice") == 0) return (PFN_vkVoidFunction)_vkDestroyDevice;
    if (strcmp(name, "vkGetDeviceQueue") == 0) return (PFN_vkVoidFunction)_vkGetDeviceQueue;
    return vk_fermi_lookup_device(name);
}

VKAPI_ATTR VkResult VKAPI_CALL vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *ver) {
    if (*ver > 5U) *ver = 5U;
    return VK_SUCCESS;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr(VkInstance inst, const char *name) {
    (void)inst; if (!name) return NULL;
    if (strcmp(name, "vkGetInstanceProcAddr") == 0) return (PFN_vkVoidFunction)vk_icdGetInstanceProcAddr;
    if (strcmp(name, "vkEnumerateInstanceVersion") == 0) return (PFN_vkVoidFunction)_vkEnumInstVer;
    if (strcmp(name, "vkEnumerateInstanceExtensionProperties") == 0) return (PFN_vkVoidFunction)_vkEnumInstExt;
    if (strcmp(name, "vkCreateInstance") == 0) return (PFN_vkVoidFunction)_vkCreateInstance;
    if (strcmp(name, "vkDestroyInstance") == 0) return (PFN_vkVoidFunction)_vkDestroyInstance;
    if (strcmp(name, "vkEnumeratePhysicalDevices") == 0) return (PFN_vkVoidFunction)_vkEnumPhysDevs;
    if (strcmp(name, "vkGetPhysicalDeviceProperties") == 0) return (PFN_vkVoidFunction)_vkGetPhysProps;
    if (strcmp(name, "vkGetPhysicalDeviceProperties2") == 0) return (PFN_vkVoidFunction)_vkGetPhysProps2;
    if (strcmp(name, "vkGetPhysicalDeviceFeatures") == 0) return (PFN_vkVoidFunction)_vkGetPhysFeats;
    if (strcmp(name, "vkGetPhysicalDeviceFeatures2") == 0) return (PFN_vkVoidFunction)_vkGetPhysFeats2;
    if (strcmp(name, "vkGetPhysicalDeviceFormatProperties") == 0) return (PFN_vkVoidFunction)_vkGetPhysFmtProps;
    if (strcmp(name, "vkGetPhysicalDeviceImageFormatProperties") == 0) return (PFN_vkVoidFunction)_vkGetPhysImgFmtProps;
    if (strcmp(name, "vkGetPhysicalDeviceSparseImageFormatProperties") == 0) return (PFN_vkVoidFunction)_vkGetPhysSparseProps;
    if (strcmp(name, "vkGetPhysicalDeviceMemoryProperties") == 0) return (PFN_vkVoidFunction)_vkGetPhysMemProps;
    if (strcmp(name, "vkGetPhysicalDeviceMemoryProperties2") == 0) return (PFN_vkVoidFunction)_vkGetPhysMemProps2;
    if (strcmp(name, "vkGetPhysicalDeviceQueueFamilyProperties") == 0) return (PFN_vkVoidFunction)_vkGetQueueFamProps;
    if (strcmp(name, "vkGetPhysicalDeviceQueueFamilyProperties2") == 0) return (PFN_vkVoidFunction)_vkGetQueueFamProps2;
    if (strcmp(name, "vkEnumerateDeviceExtensionProperties") == 0) return (PFN_vkVoidFunction)_vkEnumDevExt;
    if (strcmp(name, "vkEnumerateDeviceLayerProperties") == 0) return (PFN_vkVoidFunction)_vkEnumZero;
    if (strcmp(name, "vkCreateDevice") == 0) return (PFN_vkVoidFunction)_vkCreateDevice;
    PFN_vkVoidFunction wsi = vk_fermi_lookup_wsi_inst(name);
    if (wsi) return wsi;
    return _vkGetDeviceProcAddr(NULL, name);
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetPhysicalDeviceProcAddr(VkInstance inst, const char *name) {
    return vk_icdGetInstanceProcAddr(inst, name);
}

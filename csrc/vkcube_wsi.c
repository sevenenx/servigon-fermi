/* vkcube_wsi.c - Unmodified Standard Vulkan 1.1 WSI Rotating 3D Cube (0 fermi.h!) */
#define _POSIX_C_SOURCE 200809L
#include "vk_fermi_wsi_abi.h"
#include "vkcube_wsi_spirv.h"
#include "xdg-shell-client-protocol.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wayland-client.h>

typedef struct {
    struct wl_display *dpy; struct wl_compositor *comp; struct xdg_wm_base *wm;
    struct wl_surface *surf; struct xdg_surface *xs; struct xdg_toplevel *top; int cfg;
} wl_win_t;

static void _wm_ping(void *d, struct xdg_wm_base *wm, uint32_t s) { (void)d; xdg_wm_base_pong(wm, s); }
static const struct xdg_wm_base_listener _wm_ls = { .ping = _wm_ping };
static void _xs_cfg(void *d, struct xdg_surface *xs, uint32_t s) { xdg_surface_ack_configure(xs, s); ((wl_win_t *)d)->cfg = 1; }
static const struct xdg_surface_listener _xs_ls = { .configure = _xs_cfg };
static void _reg_add(void *d, struct wl_registry *r, uint32_t n, const char *iface, uint32_t v) {
    (void)v; wl_win_t *w = (wl_win_t *)d;
    if (strcmp(iface, wl_compositor_interface.name) == 0) w->comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
    else if (strcmp(iface, xdg_wm_base_interface.name) == 0) { w->wm = wl_registry_bind(r, n, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(w->wm, &_wm_ls, w); }
}
static void _reg_rem(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }
static const struct wl_registry_listener _reg_ls = { .global = _reg_add, .global_remove = _reg_rem };

static int _open_wl(wl_win_t *w) {
    memset(w, 0, sizeof(*w)); w->dpy = wl_display_connect(NULL);
    if (!w->dpy) return -1;
    struct wl_registry *reg = wl_display_get_registry(w->dpy);
    wl_registry_add_listener(reg, &_reg_ls, w); wl_display_roundtrip(w->dpy); wl_registry_destroy(reg);
    if (!w->comp || !w->wm) return -1;
    w->surf = wl_compositor_create_surface(w->comp); w->xs = xdg_wm_base_get_xdg_surface(w->wm, w->surf);
    xdg_surface_add_listener(w->xs, &_xs_ls, w); w->top = xdg_surface_get_toplevel(w->xs);
    xdg_toplevel_set_title(w->top, "Fermi-Servigon Vulkan 1.1 WSI Cube"); wl_surface_commit(w->surf);
    while (!w->cfg && wl_display_dispatch(w->dpy) != -1) {}
    return 0;
}
static void _close_wl(wl_win_t *w) {
    if (w->top) xdg_toplevel_destroy(w->top);
    if (w->xs) xdg_surface_destroy(w->xs);
    if (w->surf) wl_surface_destroy(w->surf);
    if (w->wm) xdg_wm_base_destroy(w->wm);
    if (w->comp) wl_compositor_destroy(w->comp);
    if (w->dpy) wl_display_disconnect(w->dpy);
}

#define LDI(g, i, n) (void *)(g)(i, #n)
#define LDD(g, d, n) (void *)(g)(d, #n)

int main(int argc, char **argv) {
    const uint32_t W = 640, H = 480;
    const int nframes = (argc > 2) ? atoi(argv[2]) : 20;
    wl_win_t win;
    if (_open_wl(&win) != 0) { fprintf(stderr, "Wayland open failed\n"); return 1; }
    void *vl = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!vl) { fprintf(stderr, "dlopen libvulkan.so.1 failed\n"); return 1; }

    PFN_vkVoidFunction (*gipa)(VkInstance, const char *) = dlsym(vl, "vkGetInstanceProcAddr");
    VkResult (*createInst)(const void *, const void *, VkInstance *) = LDI(gipa, NULL, vkCreateInstance);
    const char *iexts[2] = { "VK_KHR_surface", "VK_KHR_wayland_surface" };
    struct { int32_t s; const void *n; uint32_t f; const void *a; uint32_t lc; const char *const *ln; uint32_t ec; const char *const *en; } ici = { 1, NULL, 0, NULL, 0, NULL, 2, iexts };
    VkInstance inst = NULL;
    if (createInst(&ici, NULL, &inst) != VK_SUCCESS) { fprintf(stderr, "vkCreateInstance failed\n"); return 2; }

    VkResult (*enumPD)(VkInstance, uint32_t *, VkPhysicalDevice *) = LDI(gipa, inst, vkEnumeratePhysicalDevices);
    void (*getProps)(VkPhysicalDevice, VkPhysicalDeviceProperties *) = LDI(gipa, inst, vkGetPhysicalDeviceProperties);
    VkResult (*createWlS)(VkInstance, const VkNativeSurfaceCreateInfoKHR *, const void *, VkSurfaceKHR *) = LDI(gipa, inst, vkCreateWaylandSurfaceKHR);
    void (*destroyS)(VkInstance, VkSurfaceKHR, const void *) = LDI(gipa, inst, vkDestroySurfaceKHR);
    VkResult (*surfSup)(VkPhysicalDevice, uint32_t, VkSurfaceKHR, uint32_t *) = LDI(gipa, inst, vkGetPhysicalDeviceSurfaceSupportKHR);
    VkResult (*surfCaps)(VkPhysicalDevice, VkSurfaceKHR, VkSurfaceCapabilitiesKHR *) = LDI(gipa, inst, vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
    VkResult (*createDev)(VkPhysicalDevice, const void *, const void *, VkDevice *) = LDI(gipa, inst, vkCreateDevice);
    PFN_vkVoidFunction (*gdpa)(VkDevice, const char *) = LDI(gipa, inst, vkGetDeviceProcAddr);
    void (*destroyInst)(VkInstance, const void *) = LDI(gipa, inst, vkDestroyInstance);

    VkPhysicalDevice pds[8]; uint32_t npd = 8; VkPhysicalDevice pd = NULL;
    enumPD(inst, &npd, pds);
    for (uint32_t i = 0; i < npd; i++) {
        VkPhysicalDeviceProperties pr; getProps(pds[i], &pr);
        if (pr.vendorID == 0x10DE && pr.deviceID == 0x0DEF) { pd = pds[i]; printf("VK_WSI_DEV=%s\n", pr.deviceName); break; }
    }
    if (!pd) { fprintf(stderr, "GF108M not enumerated (npd=%u)\n", npd); return 3; }

    VkNativeSurfaceCreateInfoKHR sci = { 1000006000, NULL, 0, win.dpy, (uintptr_t)win.surf };
    VkSurfaceKHR surf = NULL; uint32_t sup = 0; VkSurfaceCapabilitiesKHR caps;
    if (createWlS(inst, &sci, NULL, &surf) != VK_SUCCESS) { fprintf(stderr, "vkCreateWaylandSurfaceKHR failed\n"); return 4; }
    surfSup(pd, 0, surf, &sup); surfCaps(pd, surf, &caps);

    float qprio = 1.0f;
    struct { int32_t s; const void *n; uint32_t f, qf, qc; const float *p; } qci = { 2, NULL, 0, 0, 1, &qprio };
    const char *dexts[1] = { "VK_KHR_swapchain" };
    struct { int32_t s; const void *n; uint32_t f, qcc; const void *qcs; uint32_t lc; const char *const *ln; uint32_t ec; const char *const *en; const void *ef; } dci = { 3, NULL, 0, 1, &qci, 0, NULL, 1, dexts, NULL };
    VkDevice dev = NULL;
    if (createDev(pd, &dci, NULL, &dev) != VK_SUCCESS) { fprintf(stderr, "vkCreateDevice failed\n"); return 5; }

    void (*getQ)(VkDevice, uint32_t, uint32_t, VkQueue *) = LDD(gdpa, dev, vkGetDeviceQueue);
    VkResult (*createSC)(VkDevice, const VkSwapchainCreateInfoKHR *, const void *, VkSwapchainKHR *) = LDD(gdpa, dev, vkCreateSwapchainKHR);
    void (*destroySC)(VkDevice, VkSwapchainKHR, const void *) = LDD(gdpa, dev, vkDestroySwapchainKHR);
    VkResult (*getSCImgs)(VkDevice, VkSwapchainKHR, uint32_t *, VkImage *) = LDD(gdpa, dev, vkGetSwapchainImagesKHR);
    VkResult (*acqNext)(VkDevice, VkSwapchainKHR, uint64_t, VkSemaphore, VkFence, uint32_t *) = LDD(gdpa, dev, vkAcquireNextImageKHR);
    VkResult (*qPresent)(VkQueue, const VkPresentInfoKHR *) = LDD(gdpa, dev, vkQueuePresentKHR);
    VkResult (*createIV)(VkDevice, const VkImageViewCreateInfo *, const void *, VkImageView *) = LDD(gdpa, dev, vkCreateImageView);
    VkResult (*createRP)(VkDevice, const void *, const void *, VkRenderPass *) = LDD(gdpa, dev, vkCreateRenderPass);
    VkResult (*createFB)(VkDevice, const VkFramebufferCreateInfo *, const void *, VkFramebuffer *) = LDD(gdpa, dev, vkCreateFramebuffer);
    VkResult (*createSM)(VkDevice, const VkShaderModuleCreateInfo *, const void *, VkShaderModule *) = LDD(gdpa, dev, vkCreateShaderModule);
    VkResult (*createPL)(VkDevice, const void *, const void *, VkPipelineLayout *) = LDD(gdpa, dev, vkCreatePipelineLayout);
    VkResult (*createGP)(VkDevice, VkPipelineCache, uint32_t, const VkGraphicsPipelineCreateInfo *, const void *, VkPipeline *) = LDD(gdpa, dev, vkCreateGraphicsPipelines);
    VkResult (*createBuf)(VkDevice, const VkBufferCreateInfo *, const void *, VkBuffer *) = LDD(gdpa, dev, vkCreateBuffer);
    void (*getBReq)(VkDevice, VkBuffer, VkMemoryRequirements *) = LDD(gdpa, dev, vkGetBufferMemoryRequirements);
    VkResult (*allocM)(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *) = LDD(gdpa, dev, vkAllocateMemory);
    VkResult (*bindB)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize) = LDD(gdpa, dev, vkBindBufferMemory);
    VkResult (*mapM)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void **) = LDD(gdpa, dev, vkMapMemory);
    void (*unmapM)(VkDevice, VkDeviceMemory) = LDD(gdpa, dev, vkUnmapMemory);
    VkResult (*createCP)(VkDevice, const void *, const void *, VkCommandPool *) = LDD(gdpa, dev, vkCreateCommandPool);
    VkResult (*allocCB)(VkDevice, const VkCommandBufferAllocateInfo *, VkCommandBuffer *) = LDD(gdpa, dev, vkAllocateCommandBuffers);
    VkResult (*beginCB)(VkCommandBuffer, const void *) = LDD(gdpa, dev, vkBeginCommandBuffer);
    VkResult (*endCB)(VkCommandBuffer) = LDD(gdpa, dev, vkEndCommandBuffer);
    void (*cmdBeginRP)(VkCommandBuffer, const VkRenderPassBeginInfo *, uint32_t) = LDD(gdpa, dev, vkCmdBeginRenderPass);
    void (*cmdEndRP)(VkCommandBuffer) = LDD(gdpa, dev, vkCmdEndRenderPass);
    void (*cmdBindP)(VkCommandBuffer, uint32_t, VkPipeline) = LDD(gdpa, dev, vkCmdBindPipeline);
    void (*cmdBindVB)(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer *, const VkDeviceSize *) = LDD(gdpa, dev, vkCmdBindVertexBuffers);
    void (*cmdBindIB)(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t) = LDD(gdpa, dev, vkCmdBindIndexBuffer);
    void (*cmdPC)(VkCommandBuffer, VkPipelineLayout, VkFlags, uint32_t, uint32_t, const void *) = LDD(gdpa, dev, vkCmdPushConstants);
    void (*cmdDrawI)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, int32_t, uint32_t) = LDD(gdpa, dev, vkCmdDrawIndexed);
    void (*cmdCopyIB)(VkCommandBuffer, VkImage, uint32_t, VkBuffer, uint32_t, const VkBufferImageCopy *) = LDD(gdpa, dev, vkCmdCopyImageToBuffer);
    VkResult (*qSubmit)(VkQueue, uint32_t, const VkSubmitInfo *, VkFence) = LDD(gdpa, dev, vkQueueSubmit);
    VkResult (*devWait)(VkDevice) = LDD(gdpa, dev, vkDeviceWaitIdle);
    void (*destroyDev)(VkDevice, const void *) = LDD(gdpa, dev, vkDestroyDevice);

    VkQueue q = NULL; getQ(dev, 0, 0, &q);
    VkSwapchainCreateInfoKHR scci = { 1000001000, NULL, 0, surf, 2, 37, 0, { W, H }, 1, 0x11, 0, 0, NULL, 1, 1, 2, 1, NULL };
    VkSwapchainKHR sc = NULL; createSC(dev, &scci, NULL, &sc);
    VkImage sc_imgs[2]; uint32_t nimg = 2; getSCImgs(dev, sc, &nimg, sc_imgs);
    VkRenderPass rp = NULL; createRP(dev, NULL, NULL, &rp);
    VkImageView ivs[2]; VkFramebuffer fbs[2];
    for (int i = 0; i < 2; i++) {
        VkImageViewCreateInfo ivci = { 15, NULL, 0, sc_imgs[i], 1, 37, {0,0,0,0}, {1,0,1,0,1} }; createIV(dev, &ivci, NULL, &ivs[i]);
        VkFramebufferCreateInfo fbci = { 37, NULL, 0, rp, 1, &ivs[i], W, H, 1 }; createFB(dev, &fbci, NULL, &fbs[i]);
    }
    uint32_t spv_vp[256], spv_fp[256];
    VkShaderModule sm_vp = NULL, sm_fp = NULL;
    VkShaderModuleCreateInfo smci = { 16, NULL, 0, vkcube_build_spv_vp(spv_vp) * 4U, spv_vp }; createSM(dev, &smci, NULL, &sm_vp);
    smci.codeSize = vkcube_build_spv_fp(spv_fp) * 4U; smci.pCode = spv_fp; createSM(dev, &smci, NULL, &sm_fp);
    VkPipelineLayout pl = NULL; createPL(dev, NULL, NULL, &pl);
    VkPipelineShaderStageCreateInfo stgs[2] = { {18, NULL, 0, 0x01U, sm_vp, "main", NULL}, {18, NULL, 0, 0x10U, sm_fp, "main", NULL} };
    VkGraphicsPipelineCreateInfo gpci = { 28, NULL, 0, 2, stgs, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, pl, rp, 0, NULL, -1 };
    VkPipeline pipe = NULL; createGP(dev, NULL, 1, &gpci, NULL, &pipe);

    vkcube_vtx_t verts[24]; uint32_t idxs[36]; vkcube_build_mesh(verts, idxs);
    size_t vsz = sizeof(verts), isz = sizeof(idxs), rbsz = (size_t)W * H * 4U;
    VkBuffer vb, ib, rb; VkDeviceMemory vm, im, rm; VkMemoryRequirements req; void *mp = NULL;
    VkBufferCreateInfo bci = { 12, NULL, 0, vsz, 0x80, 0, 0, NULL }; createBuf(dev, &bci, NULL, &vb);
    getBReq(dev, vb, &req); VkMemoryAllocateInfo mai = { 5, NULL, req.size, 0 }; allocM(dev, &mai, NULL, &vm);
    bindB(dev, vb, vm, 0); mapM(dev, vm, 0, vsz, 0, &mp); memcpy(mp, verts, vsz); unmapM(dev, vm);
    bci.size = isz; createBuf(dev, &bci, NULL, &ib); getBReq(dev, ib, &req); mai.allocationSize = req.size;
    allocM(dev, &mai, NULL, &im); bindB(dev, ib, im, 0); mapM(dev, im, 0, isz, 0, &mp); memcpy(mp, idxs, isz); unmapM(dev, im);
    bci.size = rbsz; createBuf(dev, &bci, NULL, &rb); getBReq(dev, rb, &req); mai.allocationSize = req.size;
    allocM(dev, &mai, NULL, &rm); bindB(dev, rb, rm, 0);

    VkCommandPool cp = NULL; createCP(dev, NULL, NULL, &cp);
    VkCommandBuffer cb = NULL; VkCommandBufferAllocateInfo cbai = { 40, NULL, cp, 0, 1 }; allocCB(dev, &cbai, &cb);
    struct timespec t0, t1; clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int f = 0; f < nframes; f++) {
        uint32_t idx = 0; acqNext(dev, sc, ~0ULL, NULL, NULL, &idx);
        float pc[36] = { 0 }; vkcube_make_mats(0.55f + (float)f * 0.09f, -0.42f, (float)W / (float)H, pc, pc + 16);
        pc[32] = -0.35f; pc[33] = 0.55f; pc[34] = 0.75f; pc[35] = 0.0f;
        beginCB(cb, NULL);
        VkClearValue clr = { .color = { .float32 = { 0.04f, 0.07f, 0.14f, 1.0f } } };
        VkRenderPassBeginInfo rpbi = { 43, NULL, rp, fbs[idx], {{0, 0}, {W, H}}, 1, &clr };
        cmdBeginRP(cb, &rpbi, 0); cmdBindP(cb, 0, pipe);
        VkDeviceSize off = 0; cmdBindVB(cb, 0, 1, &vb, &off); cmdBindIB(cb, ib, 0, 1);
        cmdPC(cb, pl, 0x11, 0, sizeof(pc), pc); cmdDrawI(cb, 36, 1, 0, 0, 0); cmdEndRP(cb);
        if (f == nframes - 1 && argc > 1) {
            VkBufferImageCopy bic = { 0, 0, 0, 1, 0, 0, 1, {0, 0, 0}, {W, H, 1} };
            cmdCopyIB(cb, sc_imgs[idx], 0, rb, 1, &bic);
        }
        endCB(cb);
        VkSubmitInfo si = { 4, NULL, 0, NULL, NULL, 1, &cb, 0, NULL }; qSubmit(q, 1, &si, NULL);
        VkPresentInfoKHR pi = { 1000001001, NULL, 0, NULL, 1, &sc, &idx, NULL }; qPresent(q, &pi);
        wl_display_dispatch_pending(win.dpy);
    }
    wl_display_roundtrip(win.dpy);
    devWait(dev); clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) * 1e-6;
    printf("VK_WSI_OK frames=%d total_ms=%.2f fps=%.1f surf_sup=%u sc_imgs=%u\n", nframes, ms, (double)nframes * 1e3 / ms, sup, nimg);
    if (argc > 1) { mapM(dev, rm, 0, rbsz, 0, &mp); FILE *fp = fopen(argv[1], "wb"); if (fp) { fwrite(mp, 1, rbsz, fp); fclose(fp); } }
    destroySC(dev, sc, NULL); destroyDev(dev, NULL); destroyS(inst, surf, NULL); destroyInst(inst, NULL);
    _close_wl(&win); dlclose(vl);
    return 0;
}

/* vk_fermi_wsi.c - Real Vulkan WSI (Wayland wl_shm + Xlib XShm Swapchain Present) */
#define _GNU_SOURCE
#include "vk_fermi_internal.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <unistd.h>
#include <wayland-client.h>

struct VkSurfaceKHR_T { uint32_t platform; void *dpy; uintptr_t handle; };

struct VkSwapchainKHR_T {
    VkDevice dev; uint32_t platform; void *dpy; uintptr_t handle;
    uint32_t w, h, cur; VkImage imgs[2];
    struct wl_shm *wl_shm; struct wl_buffer *wl_bufs[2]; uint32_t *wl_px[2]; void *wl_mem; size_t wl_sz;
    GC x_gc; XImage *x_img; XShmSegmentInfo x_shm; int x_use_shm;
    fermi_prime_t prime;
};
static void _shm_global(void *d, struct wl_registry *r, uint32_t n, const char *iface, uint32_t v) {
    (void)v;
    if (strcmp(iface, wl_shm_interface.name) == 0)
        ((struct VkSwapchainKHR_T *)d)->wl_shm = (struct wl_shm *)wl_registry_bind(r, n, &wl_shm_interface, 1);
}
static void _shm_rem(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }
static const struct wl_registry_listener _shm_ls = { .global = _shm_global, .global_remove = _shm_rem };

static VkResult VKAPI_CALL _createSurf(uint32_t plat, const VkNativeSurfaceCreateInfoKHR *ci, VkSurfaceKHR *out) {
    VkSurfaceKHR s = (VkSurfaceKHR)calloc(1, sizeof(*s));
    if (!s) return VK_ERROR_OUT_OF_HOST_MEMORY;
    s->platform = plat; s->dpy = ci->display; s->handle = ci->handle;
    *out = s; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _createWlSurf(VkInstance i, const VkNativeSurfaceCreateInfoKHR *ci, const void *a, VkSurfaceKHR *out) {
    (void)i; (void)a; return _createSurf(VK_ICD_WSI_PLATFORM_WAYLAND, ci, out);
}
static VkResult VKAPI_CALL _createXlibSurf(VkInstance i, const VkNativeSurfaceCreateInfoKHR *ci, const void *a, VkSurfaceKHR *out) {
    (void)i; (void)a; return _createSurf(VK_ICD_WSI_PLATFORM_XLIB, ci, out);
}
static VkResult VKAPI_CALL _createXcbSurf(VkInstance i, const VkNativeSurfaceCreateInfoKHR *ci, const void *a, VkSurfaceKHR *out) {
    (void)i; (void)a; return _createSurf(3U, ci, out);
}
static void VKAPI_CALL _destroySurf(VkInstance i, VkSurfaceKHR s, const void *a) { (void)i; (void)a; free(s); }
static VkResult VKAPI_CALL _surfSupport(VkPhysicalDevice pd, uint32_t qf, VkSurfaceKHR s, uint32_t *sup) {
    (void)pd; (void)qf; (void)s; if (sup) *sup = 1U; return VK_SUCCESS;
}
static VkBool32 VKAPI_CALL _wlPresSup(VkPhysicalDevice pd, uint32_t qf, void *d) { (void)pd; (void)qf; (void)d; return 1U; }
static VkBool32 VKAPI_CALL _xlibPresSup(VkPhysicalDevice pd, uint32_t qf, void *d, uint32_t v) { (void)pd; (void)qf; (void)d; (void)v; return 1U; }

static int g_vk_xshm_err = 0;
static int _vk_xshm_eh(Display *d, XErrorEvent *e) { (void)d; (void)e; g_vk_xshm_err = 1; return 0; }
static VkResult VKAPI_CALL _surfCaps(VkPhysicalDevice pd, VkSurfaceKHR s, VkSurfaceCapabilitiesKHR *c) {
    (void)pd; (void)s; memset(c, 0, sizeof(*c));
    c->minImageCount = 2; c->maxImageCount = 2;
    c->currentExtent = (VkExtent2D){ 0xFFFFFFFFU, 0xFFFFFFFFU };
    c->minImageExtent = (VkExtent2D){ 1, 1 }; c->maxImageExtent = (VkExtent2D){ 4096, 4096 };
    c->maxImageArrayLayers = 1; c->supportedTransforms = 1; c->currentTransform = 1;
    c->supportedCompositeAlpha = 1; c->supportedUsageFlags = 0x1F;
    return VK_SUCCESS;
}
static VkResult VKAPI_CALL _surfFormats(VkPhysicalDevice pd, VkSurfaceKHR s, uint32_t *cnt, VkSurfaceFormatKHR *fmts) {
    (void)pd; (void)s; if (!fmts) { *cnt = 2; return VK_SUCCESS; }
    if (*cnt >= 1) fmts[0] = (VkSurfaceFormatKHR){ 37, 0 };
    if (*cnt >= 2) fmts[1] = (VkSurfaceFormatKHR){ 44, 0 };
    *cnt = (*cnt >= 2) ? 2 : *cnt; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _surfModes(VkPhysicalDevice pd, VkSurfaceKHR s, uint32_t *cnt, uint32_t *modes) {
    (void)pd; (void)s; if (!modes) { *cnt = 2; return VK_SUCCESS; }
    if (*cnt >= 1) modes[0] = 2;
    if (*cnt >= 2) modes[1] = 0;
    *cnt = (*cnt >= 2) ? 2 : *cnt; return VK_SUCCESS;
}

static VkResult VKAPI_CALL _createSC(VkDevice d, const VkSwapchainCreateInfoKHR *ci, const void *a, VkSwapchainKHR *out) {
    (void)a; VkSwapchainKHR sc = (VkSwapchainKHR)calloc(1, sizeof(*sc));
    if (!sc) return VK_ERROR_OUT_OF_HOST_MEMORY;
    const vk_icd_surface_t *s = (const vk_icd_surface_t *)ci->surface;
    sc->dev = d; sc->platform = s ? s->platform : 0; sc->dpy = s ? s->dpy : NULL; sc->handle = s ? s->handle : 0;
    sc->w = ci->imageExtent.width; sc->h = ci->imageExtent.height;
    size_t fsz = (size_t)sc->w * sc->h * 4U;
    fermi_prime_init(d->gpu, &sc->prime, sc->w, sc->w, sc->h, 0, d->shader_dir);
    for (int i = 0; i < 2; i++) {
        sc->imgs[i] = (VkImage)calloc(1, sizeof(*sc->imgs[i]));
        sc->imgs[i]->width = sc->w; sc->imgs[i]->height = sc->h; sc->imgs[i]->format = ci->imageFormat;
        sc->imgs[i]->gpu_va = fermi_alloc(d->gpu, fsz, 4096, 0);
    }
    if (sc->platform == VK_ICD_WSI_PLATFORM_WAYLAND && sc->dpy) {
        struct wl_registry *reg = wl_display_get_registry((struct wl_display *)sc->dpy);
        wl_registry_add_listener(reg, &_shm_ls, sc);
        wl_display_roundtrip((struct wl_display *)sc->dpy); wl_registry_destroy(reg);
        if (sc->wl_shm) {
            sc->wl_sz = fsz * 2U;
            int fd = memfd_create("vk_fermi_sc", MFD_CLOEXEC);
            if (fd >= 0 && ftruncate(fd, (off_t)sc->wl_sz) == 0) {
                sc->wl_mem = mmap(NULL, sc->wl_sz, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                struct wl_shm_pool *pool = wl_shm_create_pool(sc->wl_shm, fd, (int32_t)sc->wl_sz);
                for (int i = 0; i < 2; i++) {
                    sc->wl_px[i] = (uint32_t *)((uint8_t *)sc->wl_mem + (size_t)i * fsz);
                    sc->wl_bufs[i] = wl_shm_pool_create_buffer(pool, (int32_t)((size_t)i * fsz), (int32_t)sc->w,
                                                               (int32_t)sc->h, (int32_t)(sc->w * 4U), WL_SHM_FORMAT_XRGB8888);
                }
                wl_shm_pool_destroy(pool);
            }
            if (fd >= 0) close(fd);
        }
    } else if (sc->platform == VK_ICD_WSI_PLATFORM_XLIB && sc->dpy && sc->handle) {
        Display *xd = (Display *)sc->dpy; int scr = DefaultScreen(xd);
        sc->x_gc = XCreateGC(xd, (Window)sc->handle, 0, NULL);
        if (XShmQueryExtension(xd)) {
            sc->x_img = XShmCreateImage(xd, DefaultVisual(xd, scr), (unsigned)DefaultDepth(xd, scr), ZPixmap, NULL, &sc->x_shm, sc->w, sc->h);
            if (sc->x_img && (sc->x_shm.shmid = shmget(IPC_PRIVATE, fsz, IPC_CREAT | 0666)) >= 0) {
                sc->x_shm.shmaddr = sc->x_img->data = (char *)shmat(sc->x_shm.shmid, NULL, 0);
                sc->x_shm.readOnly = False;
                int (*old_eh)(Display *, XErrorEvent *) = XSetErrorHandler(_vk_xshm_eh); g_vk_xshm_err = 0;
                if (XShmAttach(xd, &sc->x_shm)) { XSync(xd, False); if (!g_vk_xshm_err) sc->x_use_shm = 1; }
                XSetErrorHandler(old_eh); shmctl(sc->x_shm.shmid, IPC_RMID, NULL);
                if (!sc->x_use_shm) { shmdt(sc->x_shm.shmaddr); sc->x_img->data = NULL; XDestroyImage(sc->x_img); sc->x_img = NULL; }
            }
        }
    }
    *out = sc; return VK_SUCCESS;
}

static void VKAPI_CALL _destroySC(VkDevice d, VkSwapchainKHR sc, const void *a) {
    (void)a; if (!sc) return;
    for (int i = 0; i < 2; i++) {
        if (sc->wl_bufs[i]) wl_buffer_destroy(sc->wl_bufs[i]);
        if (sc->imgs[i]) { fermi_free(d->gpu, sc->imgs[i]->gpu_va); free(sc->imgs[i]); }
    }
    if (sc->wl_mem) munmap(sc->wl_mem, sc->wl_sz);
    if (sc->wl_shm) wl_shm_destroy(sc->wl_shm);
    if (sc->x_use_shm && sc->dpy) { XShmDetach((Display *)sc->dpy, &sc->x_shm); sc->x_img->data = NULL; XDestroyImage(sc->x_img); shmdt(sc->x_shm.shmaddr); }
    if (sc->x_gc && sc->dpy) XFreeGC((Display *)sc->dpy, sc->x_gc);
    fermi_prime_fini(d->gpu, &sc->prime); free(sc);
}
static VkResult VKAPI_CALL _getSCImgs(VkDevice d, VkSwapchainKHR sc, uint32_t *cnt, VkImage *out) {
    (void)d; if (!out) { *cnt = 2; return VK_SUCCESS; }
    for (uint32_t i = 0; i < *cnt && i < 2; i++) out[i] = sc->imgs[i];
    *cnt = (*cnt >= 2) ? 2 : *cnt; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _acquireNext(VkDevice d, VkSwapchainKHR sc, uint64_t to, VkSemaphore sem, VkFence f, uint32_t *idx) {
    (void)d; (void)to; (void)sem; if (f) f->signaled = 1;
    *idx = sc->cur; sc->cur ^= 1U; return VK_SUCCESS;
}
static VkResult VKAPI_CALL _queuePresent(VkQueue q, const VkPresentInfoKHR *pi) {
    for (uint32_t i = 0; i < pi->swapchainCount; i++) {
        VkSwapchainKHR sc = pi->pSwapchains[i]; uint32_t idx = pi->pImageIndices[i] & 1U;
        if (sc->platform == VK_ICD_WSI_PLATFORM_WAYLAND && sc->wl_bufs[idx] && sc->handle) {
            fermi_prime_present_xrgb(q->dev->gpu, &sc->prime, sc->imgs[idx]->gpu_va, sc->wl_px[idx]);
            struct wl_surface *ws = (struct wl_surface *)sc->handle;
            wl_surface_attach(ws, sc->wl_bufs[idx], 0, 0);
            wl_surface_damage_buffer(ws, 0, 0, (int32_t)sc->w, (int32_t)sc->h);
            wl_surface_commit(ws); wl_display_flush((struct wl_display *)sc->dpy);
        } else if (sc->platform == VK_ICD_WSI_PLATFORM_XLIB && sc->x_use_shm && sc->dpy) {
            fermi_prime_present_xrgb(q->dev->gpu, &sc->prime, sc->imgs[idx]->gpu_va, (uint32_t *)sc->x_img->data);
            XShmPutImage((Display *)sc->dpy, (Window)sc->handle, sc->x_gc, sc->x_img, 0, 0, 0, 0, sc->w, sc->h, False);
            XFlush((Display *)sc->dpy);
        }
        if (pi->pResults) pi->pResults[i] = VK_SUCCESS;
    }
    return VK_SUCCESS;
}

PFN_vkVoidFunction vk_fermi_lookup_wsi_inst(const char *n) {
    if (strcmp(n, "vkCreateWaylandSurfaceKHR") == 0) return (PFN_vkVoidFunction)_createWlSurf;
    if (strcmp(n, "vkCreateXlibSurfaceKHR") == 0) return (PFN_vkVoidFunction)_createXlibSurf;
    if (strcmp(n, "vkCreateXcbSurfaceKHR") == 0) return (PFN_vkVoidFunction)_createXcbSurf;
    if (strcmp(n, "vkGetPhysicalDeviceXcbPresentationSupportKHR") == 0) return (PFN_vkVoidFunction)_xlibPresSup;
    if (strcmp(n, "vkDestroySurfaceKHR") == 0) return (PFN_vkVoidFunction)_destroySurf;
    if (strcmp(n, "vkGetPhysicalDeviceSurfaceSupportKHR") == 0) return (PFN_vkVoidFunction)_surfSupport;
    if (strcmp(n, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR") == 0) return (PFN_vkVoidFunction)_surfCaps;
    if (strcmp(n, "vkGetPhysicalDeviceSurfaceFormatsKHR") == 0) return (PFN_vkVoidFunction)_surfFormats;
    if (strcmp(n, "vkGetPhysicalDeviceSurfacePresentModesKHR") == 0) return (PFN_vkVoidFunction)_surfModes;
    if (strcmp(n, "vkGetPhysicalDeviceWaylandPresentationSupportKHR") == 0) return (PFN_vkVoidFunction)_wlPresSup;
    if (strcmp(n, "vkGetPhysicalDeviceXlibPresentationSupportKHR") == 0) return (PFN_vkVoidFunction)_xlibPresSup;
    return NULL;
}
PFN_vkVoidFunction vk_fermi_lookup_wsi_dev(const char *n) {
    if (strcmp(n, "vkCreateSwapchainKHR") == 0) return (PFN_vkVoidFunction)_createSC;
    if (strcmp(n, "vkDestroySwapchainKHR") == 0) return (PFN_vkVoidFunction)_destroySC;
    if (strcmp(n, "vkGetSwapchainImagesKHR") == 0) return (PFN_vkVoidFunction)_getSCImgs;
    if (strcmp(n, "vkAcquireNextImageKHR") == 0) return (PFN_vkVoidFunction)_acquireNext;
    if (strcmp(n, "vkQueuePresentKHR") == 0) return (PFN_vkVoidFunction)_queuePresent;
    return NULL;
}

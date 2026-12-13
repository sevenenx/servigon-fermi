/* libegl_gbm_ext.c - EGL_PLATFORM_GBM_KHR + EGL_LINUX_DMA_BUF_EXT + EGLImage Import */
#define _GNU_SOURCE
#include "gles_fermi_internal.h"
#include "libgbm_fermi_internal.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

EGLDisplay eglGetPlatformDisplay(EGLenum platform, void *native_display, const EGLAttrib *attribs) {
    (void)platform; (void)attribs;
    return eglGetDisplay((EGLNativeDisplayType)native_display);
}

EGLDisplay eglGetPlatformDisplayEXT(EGLenum platform, void *native_display, const EGLint *attribs) {
    (void)platform; (void)attribs;
    return eglGetDisplay((EGLNativeDisplayType)native_display);
}

EGLSurface eglCreatePlatformWindowSurface(EGLDisplay dpy, EGLConfig cfg, void *native_win,
                                          const EGLAttrib *attribs) {
    (void)attribs;
    return eglCreateWindowSurface(dpy, cfg, (EGLNativeWindowType)(uintptr_t)native_win, NULL);
}

EGLSurface eglCreatePlatformWindowSurfaceEXT(EGLDisplay dpy, EGLConfig cfg, void *native_win,
                                             const EGLint *attribs) {
    return eglCreateWindowSurface(dpy, cfg, (EGLNativeWindowType)(uintptr_t)native_win, attribs);
}

static EGLImage _create_dmabuf_img(uint32_t w, uint32_t h, uint32_t fourcc, int fd,
                                   uint32_t pitch, uint32_t offset) {
    if (fd < 0 || w == 0 || h == 0) return EGL_NO_IMAGE;
    if (pitch == 0) pitch = w * 4U;
    size_t sz = ((size_t)offset + (size_t)pitch * h + 4095U) & ~4095U;
    void *p = mmap(NULL, sz, PROT_READ, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) return EGL_NO_IMAGE;
    fegl_image_t *im = (fegl_image_t *)calloc(1, sizeof(*im));
    if (!im) { munmap(p, sz); return EGL_NO_IMAGE; }
    im->magic = FEGL_IMG_MAGIC; im->width = w; im->height = h; im->fourcc = fourcc;
    im->pitch = pitch; im->offset = offset; im->dmabuf_fd = dup(fd);
    im->map_ptr = p; im->map_size = sz;
    return (EGLImage)im;
}

EGLImageKHR eglCreateImageKHR(EGLDisplay dpy, EGLContext ctx, EGLenum target,
                              EGLClientBuffer buffer, const EGLint *attribs) {
    (void)dpy; (void)ctx; (void)buffer;
    if (target != EGL_LINUX_DMA_BUF_EXT || !attribs) return EGL_NO_IMAGE_KHR;
    uint32_t w = 0, h = 0, fourcc = 0, pitch = 0, off = 0; int fd = -1;
    for (int i = 0; attribs[i] != EGL_NONE; i += 2) {
        if (attribs[i] == EGL_WIDTH) w = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_HEIGHT) h = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_LINUX_DRM_FOURCC_EXT) fourcc = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_FD_EXT) fd = (int)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_OFFSET_EXT) off = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_PITCH_EXT) pitch = (uint32_t)attribs[i + 1];
    }
    return (EGLImageKHR)_create_dmabuf_img(w, h, fourcc, fd, pitch, off);
}

EGLImage eglCreateImage(EGLDisplay dpy, EGLContext ctx, EGLenum target,
                        EGLClientBuffer buffer, const EGLAttrib *attribs) {
    (void)dpy; (void)ctx; (void)buffer;
    if (target != EGL_LINUX_DMA_BUF_EXT || !attribs) return EGL_NO_IMAGE;
    uint32_t w = 0, h = 0, fourcc = 0, pitch = 0, off = 0; int fd = -1;
    for (int i = 0; attribs[i] != EGL_NONE; i += 2) {
        if (attribs[i] == EGL_WIDTH) w = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_HEIGHT) h = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_LINUX_DRM_FOURCC_EXT) fourcc = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_FD_EXT) fd = (int)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_OFFSET_EXT) off = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_DMA_BUF_PLANE0_PITCH_EXT) pitch = (uint32_t)attribs[i + 1];
    }
    return _create_dmabuf_img(w, h, fourcc, fd, pitch, off);
}

EGLBoolean eglDestroyImageKHR(EGLDisplay dpy, EGLImageKHR image) {
    (void)dpy; fegl_image_t *im = (fegl_image_t *)image;
    if (!im || im->magic != FEGL_IMG_MAGIC) return EGL_FALSE;
    if (im->map_ptr) munmap(im->map_ptr, im->map_size);
    if (im->dmabuf_fd >= 0) close(im->dmabuf_fd);
    free(im);
    return EGL_TRUE;
}

EGLBoolean eglDestroyImage(EGLDisplay dpy, EGLImage image) {
    return eglDestroyImageKHR(dpy, (EGLImageKHR)image);
}

/* Upload zero-copy DMA-BUF EGLImage (XRGB8888/ARGB8888 -> RGBA8) to bound GL texture */
void glEGLImageTargetTexture2DOES(uint32_t target, void *image) {
    (void)target;
    fgl_ctx_t *c = fgl_get_current_ctx();
    fegl_image_t *im = (fegl_image_t *)image;
    if (!c || !im || im->magic != FEGL_IMG_MAGIC || !im->map_ptr) return;
    uint32_t tid = c->bound_tex;
    if (tid == 0 || tid >= FGL_MAX_OBJS) return;
    uint8_t *rgba = (uint8_t *)malloc((size_t)im->width * im->height * 4U);
    if (!rgba) return;
    const uint8_t *base = (const uint8_t *)im->map_ptr + im->offset;
    for (uint32_t y = 0; y < im->height; y++) {
        const uint32_t *src = (const uint32_t *)(base + (size_t)y * im->pitch);
        uint8_t *dst = rgba + (size_t)y * im->width * 4U;
        for (uint32_t x = 0; x < im->width; x++) {
            uint32_t p = src[x];
            dst[x * 4 + 0] = (uint8_t)((p >> 16) & 0xFFU);
            dst[x * 4 + 1] = (uint8_t)((p >> 8) & 0xFFU);
            dst[x * 4 + 2] = (uint8_t)(p & 0xFFU);
            dst[x * 4 + 3] = 255U;
        }
    }
    uint32_t slot = 0;
    if (fermi_3d_upload_tex(c->gpu, &c->st3d, im->width, im->height, rgba, 1, &slot) == 0) {
        c->texs[tid].tex_slot = slot;
        c->texs[tid].width = im->width;
        c->texs[tid].height = im->height;
        c->texs[tid].valid = 1;
    }
    free(rgba);
}

int fegl_swap_gbm_surface(fgl_ctx_t *c, void *gbm_surf_ptr, fermi_prime_t *prime) {
    struct gbm_surface *gs = (struct gbm_surface *)gbm_surf_ptr;
    if (!c || !gs || gs->magic != FGBM_SURF_MAGIC) return -1;
    int bi = gs->back_idx;
    if (gs->locked[bi] && !gs->locked[bi ^ 1]) bi ^= 1;
    struct gbm_bo *bo = gs->bos[bi];
    if (!bo || !bo->cpu_ptr) return -1;
    if (!prime->ready)
        fermi_prime_init(c->gpu, prime, gs->width, bo->stride / 4U, gs->height, 0, c->shader_dir);
    fermi_prime_present_xrgb(c->gpu, prime, c->st3d.fb_va, (uint32_t *)bo->cpu_ptr);
    gs->front_idx = bi;
    gs->back_idx = bi ^ 1;
    return 0;
}

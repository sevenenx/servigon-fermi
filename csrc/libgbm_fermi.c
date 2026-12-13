/* libgbm_fermi.c - Drop-in libgbm.so.1 Backed by GF108M /dev/dri/renderD* + PCIe GTT DMA-BUF */
#include "libgbm_fermi_internal.h"

#include <drm/drm.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_mode.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <xf86drm.h>

static uint32_t _bpp(uint32_t fmt) {
    if (fmt == GBM_FORMAT_RGB565 || fmt == GBM_FORMAT_BGR565) return 16U;
    if (fmt == GBM_FORMAT_R8) return 8U;
    if (fmt == GBM_FORMAT_XBGR16161616F || fmt == GBM_FORMAT_ABGR16161616F) return 64U;
    return 32U;
}

static uint32_t _norm_fmt(uint32_t fmt) {
    if (fmt == GBM_BO_FORMAT_XRGB8888) return GBM_FORMAT_XRGB8888;
    if (fmt == GBM_BO_FORMAT_ARGB8888) return GBM_FORMAT_ARGB8888;
    return fmt;
}

struct gbm_device *gbm_create_device(int fd) {
    if (fd < 0) return NULL;
    struct gbm_device *d = (struct gbm_device *)calloc(1, sizeof(*d));
    if (!d) return NULL;
    d->magic = FGBM_DEV_MAGIC;
    d->drm_fd = fd;
    const char *sock = getenv("FERMI_SOCK");
    d->gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    return d;
}

void gbm_device_destroy(struct gbm_device *gbm) {
    if (!gbm) return;
    if (gbm->gpu) fermi_close(gbm->gpu);
    free(gbm);
}

int gbm_device_get_fd(struct gbm_device *gbm) { return gbm ? gbm->drm_fd : -1; }
const char *gbm_device_get_backend_name(struct gbm_device *gbm) { (void)gbm; return "fermi"; }

int gbm_device_is_format_supported(struct gbm_device *gbm, uint32_t fmt, uint32_t flags) {
    (void)gbm; (void)flags; fmt = _norm_fmt(fmt);
    return fmt == GBM_FORMAT_XRGB8888 || fmt == GBM_FORMAT_ARGB8888 ||
           fmt == GBM_FORMAT_XBGR8888 || fmt == GBM_FORMAT_ABGR8888 ||
           fmt == GBM_FORMAT_RGB565 || fmt == GBM_FORMAT_NV12 || fmt == GBM_FORMAT_R8;
}

int gbm_device_get_format_modifier_plane_count(struct gbm_device *g, uint32_t f, uint64_t m) {
    (void)g; (void)m; return (_norm_fmt(f) == GBM_FORMAT_NV12) ? 2 : 1;
}

struct gbm_bo *gbm_bo_create(struct gbm_device *gbm, uint32_t w, uint32_t h, uint32_t fmt, uint32_t flags) {
    if (!gbm || w == 0 || h == 0) return NULL;
    fmt = _norm_fmt(fmt);
    struct gbm_bo *bo = (struct gbm_bo *)calloc(1, sizeof(*bo));
    if (!bo) return NULL;
    bo->magic = FGBM_BO_MAGIC; bo->dev = gbm; bo->width = w; bo->height = h;
    bo->format = fmt; bo->flags = flags; bo->dmabuf_fd = -1; bo->modifier = DRM_FORMAT_MOD_LINEAR;
    uint32_t bpp = _bpp(fmt);
    bo->stride = ((w * (bpp / 8U)) + 63U) & ~63U;
    bo->size = ((uint64_t)bo->stride * h + 4095ULL) & ~4095ULL;

    /* Primary zero-copy path: 40-bit GF108M PCIe GTT dma-buf -> import into Linux 7.0 DRM GEM */
    if (gbm->gpu && fermi_gtt_alloc(gbm->gpu, (size_t)bo->size, &bo->gtt) == 0) {
        bo->has_gtt = 1; bo->cpu_ptr = bo->gtt.cpu_ptr; bo->dmabuf_fd = bo->gtt.dmabuf_fd;
        if (drmPrimeFDToHandle(gbm->drm_fd, bo->dmabuf_fd, &bo->gem_handle) == 0 && bo->gem_handle)
            return bo;
        /* Fallback if drm_fd rejects PRIME import (e.g. non-DRM fd): keep GTT handle */
        bo->gem_handle = 1U;
        return bo;
    }
    /* Pure DRM dumb buffer fallback when fermi-daemon is absent */
    struct drm_mode_create_dumb cd = { .height = h, .width = w, .bpp = bpp };
    if (drmIoctl(gbm->drm_fd, DRM_IOCTL_MODE_CREATE_DUMB, &cd) != 0) { free(bo); return NULL; }
    bo->is_dumb = 1; bo->gem_handle = cd.handle; bo->stride = cd.pitch; bo->size = cd.size;
    struct drm_mode_map_dumb md = { .handle = cd.handle };
    if (drmIoctl(gbm->drm_fd, DRM_IOCTL_MODE_MAP_DUMB, &md) == 0) {
        void *p = mmap(NULL, (size_t)cd.size, PROT_READ | PROT_WRITE, MAP_SHARED, gbm->drm_fd, (off_t)md.offset);
        if (p != MAP_FAILED) bo->cpu_ptr = p;
    }
    drmPrimeHandleToFD(gbm->drm_fd, cd.handle, DRM_CLOEXEC | DRM_RDWR, &bo->dmabuf_fd);
    return bo;
}

struct gbm_bo *gbm_bo_create_with_modifiers(struct gbm_device *g, uint32_t w, uint32_t h, uint32_t f, const uint64_t *m, unsigned int c) {
    (void)m; (void)c; return gbm_bo_create(g, w, h, f, GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
}
struct gbm_bo *gbm_bo_create_with_modifiers2(struct gbm_device *g, uint32_t w, uint32_t h, uint32_t f, const uint64_t *m, unsigned int c, uint32_t fl) {
    (void)m; (void)c; return gbm_bo_create(g, w, h, f, fl);
}

struct gbm_bo *gbm_bo_import(struct gbm_device *gbm, uint32_t type, void *buf, uint32_t flags) {
    if (!gbm || !buf) return NULL;
    int fd = -1; uint32_t w = 0, h = 0, stride = 0, fmt = GBM_FORMAT_XRGB8888;
    uint64_t mod = DRM_FORMAT_MOD_LINEAR;
    if (type == GBM_BO_IMPORT_FD) {
        struct gbm_import_fd_data *d = (struct gbm_import_fd_data *)buf;
        fd = d->fd; w = d->width; h = d->height; stride = d->stride; fmt = d->format;
    } else if (type == GBM_BO_IMPORT_FD_MODIFIER) {
        struct gbm_import_fd_modifier_data *d = (struct gbm_import_fd_modifier_data *)buf;
        fd = d->fds[0]; w = d->width; h = d->height; stride = (uint32_t)d->strides[0];
        fmt = d->format; mod = d->modifier;
    } else return NULL;
    if (fd < 0 || w == 0 || h == 0) return NULL;
    struct gbm_bo *bo = (struct gbm_bo *)calloc(1, sizeof(*bo));
    if (!bo) return NULL;
    bo->magic = FGBM_BO_MAGIC; bo->dev = gbm; bo->width = w; bo->height = h; bo->stride = stride;
    bo->format = _norm_fmt(fmt); bo->flags = flags; bo->modifier = mod; bo->is_imported = 1;
    bo->size = ((uint64_t)stride * h + 4095ULL) & ~4095ULL;
    bo->dmabuf_fd = dup(fd);
    drmPrimeFDToHandle(gbm->drm_fd, fd, &bo->gem_handle);
    void *p = mmap(NULL, (size_t)bo->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p != MAP_FAILED) bo->cpu_ptr = p;
    return bo;
}

void gbm_bo_destroy(struct gbm_bo *bo) {
    if (!bo) return;
    if (bo->destroy_user_data) bo->destroy_user_data(bo, bo->user_data);
    if (bo->has_gtt) {
        if (bo->gem_handle && bo->dev) {
            struct drm_gem_close gc = { .handle = bo->gem_handle };
            drmIoctl(bo->dev->drm_fd, DRM_IOCTL_GEM_CLOSE, &gc);
        }
        if (bo->dev && bo->dev->gpu) fermi_gtt_free(bo->dev->gpu, &bo->gtt);
    } else {
        if (bo->cpu_ptr) munmap(bo->cpu_ptr, (size_t)bo->size);
        if (bo->dmabuf_fd >= 0) close(bo->dmabuf_fd);
        if (bo->is_dumb && bo->dev) {
            struct drm_mode_destroy_dumb dd = { .handle = bo->gem_handle };
            drmIoctl(bo->dev->drm_fd, DRM_IOCTL_MODE_DESTROY_DUMB, &dd);
        } else if (bo->gem_handle && bo->dev) {
            struct drm_gem_close gc = { .handle = bo->gem_handle };
            drmIoctl(bo->dev->drm_fd, DRM_IOCTL_GEM_CLOSE, &gc);
        }
    }
    free(bo);
}

void *gbm_bo_map(struct gbm_bo *bo, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                 uint32_t fl, uint32_t *stride, void **map_data) {
    (void)w; (void)h; (void)fl; if (!bo || !bo->cpu_ptr) return NULL;
    if (stride) *stride = bo->stride;
    if (map_data) *map_data = bo->cpu_ptr;
    return (uint8_t *)bo->cpu_ptr + (size_t)y * bo->stride + (size_t)x * (_bpp(bo->format) / 8U);
}
void gbm_bo_unmap(struct gbm_bo *b, void *m) { (void)b; (void)m; }
int  gbm_bo_write(struct gbm_bo *b, const void *buf, size_t n) { if (!b || !b->cpu_ptr || !buf || n > b->size) return -1; memcpy(b->cpu_ptr, buf, n); return 0; }
uint32_t gbm_bo_get_width(struct gbm_bo *b)  { return b ? b->width : 0; }
uint32_t gbm_bo_get_height(struct gbm_bo *b) { return b ? b->height : 0; }
uint32_t gbm_bo_get_stride(struct gbm_bo *b) { return b ? b->stride : 0; }
uint32_t gbm_bo_get_stride_for_plane(struct gbm_bo *b, int p) { return (b && p == 0) ? b->stride : 0; }
uint32_t gbm_bo_get_format(struct gbm_bo *b) { return b ? b->format : 0; }
uint32_t gbm_bo_get_bpp(struct gbm_bo *b)    { return b ? _bpp(b->format) : 0; }
uint32_t gbm_bo_get_offset(struct gbm_bo *b, int p) { (void)b; (void)p; return 0; }
struct gbm_device *gbm_bo_get_device(struct gbm_bo *b) { return b ? b->dev : NULL; }
union gbm_bo_handle gbm_bo_get_handle(struct gbm_bo *b) { union gbm_bo_handle h = { .u32 = b ? b->gem_handle : 0 }; return h; }
union gbm_bo_handle gbm_bo_get_handle_for_plane(struct gbm_bo *b, int p) { (void)p; return gbm_bo_get_handle(b); }
int gbm_bo_get_fd(struct gbm_bo *b) { return (b && b->dmabuf_fd >= 0) ? dup(b->dmabuf_fd) : -1; }
int gbm_bo_get_fd_for_plane(struct gbm_bo *b, int p) { return p == 0 ? gbm_bo_get_fd(b) : -1; }
uint64_t gbm_bo_get_modifier(struct gbm_bo *b) { return b ? b->modifier : 0; }
int gbm_bo_get_plane_count(struct gbm_bo *b) { return (b && b->format == GBM_FORMAT_NV12) ? 2 : 1; }
void gbm_bo_set_user_data(struct gbm_bo *b, void *d, void (*fn)(struct gbm_bo *, void *)) { if (b) { b->user_data = d; b->destroy_user_data = fn; } }
void *gbm_bo_get_user_data(struct gbm_bo *b) { return b ? b->user_data : NULL; }

struct gbm_surface *gbm_surface_create(struct gbm_device *gbm, uint32_t w, uint32_t h, uint32_t fmt, uint32_t fl) {
    if (!gbm || w == 0 || h == 0) return NULL;
    struct gbm_surface *s = (struct gbm_surface *)calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->magic = FGBM_SURF_MAGIC; s->dev = gbm; s->width = w; s->height = h;
    s->format = _norm_fmt(fmt); s->flags = fl; s->front_idx = 0; s->back_idx = 1;
    s->bos[0] = gbm_bo_create(gbm, w, h, s->format, fl);
    s->bos[1] = gbm_bo_create(gbm, w, h, s->format, fl);
    if (!s->bos[0] || !s->bos[1]) { gbm_surface_destroy(s); return NULL; }
    return s;
}
struct gbm_surface *gbm_surface_create_with_modifiers(struct gbm_device *g, uint32_t w, uint32_t h, uint32_t f, const uint64_t *m, unsigned int c) { (void)m; (void)c; return gbm_surface_create(g, w, h, f, GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING); }
struct gbm_surface *gbm_surface_create_with_modifiers2(struct gbm_device *g, uint32_t w, uint32_t h, uint32_t f, const uint64_t *m, unsigned int c, uint32_t fl) { (void)m; (void)c; return gbm_surface_create(g, w, h, f, fl); }
struct gbm_bo *gbm_surface_lock_front_buffer(struct gbm_surface *s) { if (!s) return NULL; s->locked[s->front_idx] = 1; return s->bos[s->front_idx]; }
void gbm_surface_release_buffer(struct gbm_surface *s, struct gbm_bo *bo) { if (!s || !bo) return; if (s->bos[0] == bo) s->locked[0] = 0; else if (s->bos[1] == bo) s->locked[1] = 0; }
int gbm_surface_has_free_buffers(struct gbm_surface *s) { return s && (!s->locked[0] || !s->locked[1]); }
void gbm_surface_destroy(struct gbm_surface *s) { if (!s) return; gbm_bo_destroy(s->bos[0]); gbm_bo_destroy(s->bos[1]); free(s); }
char *gbm_format_get_name(uint32_t f, struct gbm_format_name_desc *d) { if (!d) return NULL; memcpy(d->name, &f, 4); d->name[4] = '\0'; return d->name; }

/* fermi_viewer_wl.c - Native Double-Buffered Wayland wl_shm + xdg-shell Presenter */
#define _GNU_SOURCE
#include "fermi_viewer.h"
#include "xdg-shell-client-protocol.h"

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>

struct fv_win {
    struct wl_display    *dpy;
    struct wl_registry   *reg;
    struct wl_compositor *comp;
    struct wl_shm        *shm;
    struct xdg_wm_base   *wm_base;
    struct wl_surface    *surf;
    struct xdg_surface   *xdg_surf;
    struct xdg_toplevel  *toplevel;
    struct wl_buffer     *bufs[2];
    uint32_t             *pixels[2];
    int                   busy[2];
    void                 *pool_mem;
    size_t                pool_sz;
    uint32_t              w, h;
    int                   configured, closed, cur;
};

static void _wm_ping(void *d, struct xdg_wm_base *wm, uint32_t s) { (void)d; xdg_wm_base_pong(wm, s); }
static const struct xdg_wm_base_listener _wm_ls = { .ping = _wm_ping };

static void _reg_global(void *d, struct wl_registry *r, uint32_t n, const char *iface, uint32_t v) {
    struct fv_win *w = (struct fv_win *)d;
    (void)v;
    if (strcmp(iface, wl_compositor_interface.name) == 0)
        w->comp = (struct wl_compositor *)wl_registry_bind(r, n, &wl_compositor_interface, 4);
    else if (strcmp(iface, wl_shm_interface.name) == 0)
        w->shm = (struct wl_shm *)wl_registry_bind(r, n, &wl_shm_interface, 1);
    else if (strcmp(iface, xdg_wm_base_interface.name) == 0) {
        w->wm_base = (struct xdg_wm_base *)wl_registry_bind(r, n, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(w->wm_base, &_wm_ls, w);
    }
}
static void _reg_rem(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }
static const struct wl_registry_listener _reg_ls = { .global = _reg_global, .global_remove = _reg_rem };

static void _xs_cfg(void *d, struct xdg_surface *xs, uint32_t s) {
    struct fv_win *w = (struct fv_win *)d;
    xdg_surface_ack_configure(xs, s);
    w->configured = 1;
}
static const struct xdg_surface_listener _xs_ls = { .configure = _xs_cfg };

static void _top_cfg(void *d, struct xdg_toplevel *t, int32_t ww, int32_t hh, struct wl_array *st) {
    (void)d; (void)t; (void)ww; (void)hh; (void)st;
}
static void _top_close(void *d, struct xdg_toplevel *t) { (void)t; ((struct fv_win *)d)->closed = 1; }
static const struct xdg_toplevel_listener _top_ls = { .configure = _top_cfg, .close = _top_close };

static void _buf_rel(void *d, struct wl_buffer *b) {
    struct fv_win *w = (struct fv_win *)d;
    if (b == w->bufs[0]) w->busy[0] = 0;
    if (b == w->bufs[1]) w->busy[1] = 0;
}
static const struct wl_buffer_listener _buf_ls = { .release = _buf_rel };

fv_win_t *fv_wl_open(uint32_t width, uint32_t height, const char *title) {
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) return NULL;
    struct fv_win *w = (struct fv_win *)calloc(1, sizeof(*w));
    if (!w) { wl_display_disconnect(dpy); return NULL; }
    w->dpy = dpy; w->w = width; w->h = height;
    w->reg = wl_display_get_registry(dpy);
    wl_registry_add_listener(w->reg, &_reg_ls, w);
    wl_display_roundtrip(dpy);
    if (!w->comp || !w->shm || !w->wm_base) { fv_wl_close(w); return NULL; }

    size_t fsz = (size_t)width * height * 4U;
    w->pool_sz = fsz * 2U;
    int fd = memfd_create("fermi_wl_shm", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, (off_t)w->pool_sz) != 0) {
        if (fd >= 0) close(fd);
        fv_wl_close(w);
        return NULL;
    }
    w->pool_mem = mmap(NULL, w->pool_sz, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (w->pool_mem == MAP_FAILED) { w->pool_mem = NULL; close(fd); fv_wl_close(w); return NULL; }
    struct wl_shm_pool *pool = wl_shm_create_pool(w->shm, fd, (int32_t)w->pool_sz);
    close(fd);
    for (int i = 0; i < 2; i++) {
        w->pixels[i] = (uint32_t *)((uint8_t *)w->pool_mem + (size_t)i * fsz);
        w->bufs[i] = wl_shm_pool_create_buffer(pool, (int32_t)((size_t)i * fsz), (int32_t)width,
                                               (int32_t)height, (int32_t)(width * 4U), WL_SHM_FORMAT_XRGB8888);
        wl_buffer_add_listener(w->bufs[i], &_buf_ls, w);
    }
    wl_shm_pool_destroy(pool);

    w->surf = wl_compositor_create_surface(w->comp);
    w->xdg_surf = xdg_wm_base_get_xdg_surface(w->wm_base, w->surf);
    xdg_surface_add_listener(w->xdg_surf, &_xs_ls, w);
    w->toplevel = xdg_surface_get_toplevel(w->xdg_surf);
    xdg_toplevel_add_listener(w->toplevel, &_top_ls, w);
    xdg_toplevel_set_title(w->toplevel, title);
    xdg_toplevel_set_app_id(w->toplevel, "fermi-viewer");
    wl_surface_commit(w->surf);
    for (int i = 0; i < 20 && !w->configured; i++) wl_display_roundtrip(w->dpy);
    return w;
}

void fv_wl_present_xrgb(fv_win_t *w, const uint32_t *xrgb, const char *title) {
    if (!w || w->closed) return;
    wl_display_dispatch_pending(w->dpy);
    int idx = w->busy[w->cur] ? (w->cur ^ 1) : w->cur;
    w->cur = idx ^ 1;
    memcpy(w->pixels[idx], xrgb, (size_t)w->w * w->h * 4U);
    if (title) xdg_toplevel_set_title(w->toplevel, title);
    w->busy[idx] = 1;
    wl_surface_attach(w->surf, w->bufs[idx], 0, 0);
    wl_surface_damage_buffer(w->surf, 0, 0, (int32_t)w->w, (int32_t)w->h);
    wl_surface_commit(w->surf);
    wl_display_flush(w->dpy);
}

int fv_wl_poll_closed(fv_win_t *w) {
    if (!w) return 1;
    wl_display_dispatch_pending(w->dpy);
    return w->closed;
}

void fv_wl_close(fv_win_t *w) {
    if (!w) return;
    if (w->toplevel) xdg_toplevel_destroy(w->toplevel);
    if (w->xdg_surf) xdg_surface_destroy(w->xdg_surf);
    if (w->surf) wl_surface_destroy(w->surf);
    for (int i = 0; i < 2; i++) if (w->bufs[i]) wl_buffer_destroy(w->bufs[i]);
    if (w->pool_mem) munmap(w->pool_mem, w->pool_sz);
    if (w->wm_base) xdg_wm_base_destroy(w->wm_base);
    if (w->shm) wl_shm_destroy(w->shm);
    if (w->comp) wl_compositor_destroy(w->comp);
    if (w->reg) wl_registry_destroy(w->reg);
    if (w->dpy) { wl_display_flush(w->dpy); wl_display_disconnect(w->dpy); }
    free(w);
}

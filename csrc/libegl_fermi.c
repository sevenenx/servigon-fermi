/* libegl_fermi.c - Drop-in EGL 1.4 (X11 XShm + Wayland + Pbuffer -> GF108M) */
#define _GNU_SOURCE
#include "gles_fermi_internal.h"
#include "libgbm_fermi_internal.h"
#include <EGL/egl.h>

extern int fegl_swap_gbm_surface(fgl_ctx_t *c, void *gbm_surf_ptr, fermi_prime_t *prime);

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <wayland-client.h>

typedef struct { int is_wl, is_x11, is_gbm; void *native; } fegl_dpy_t;
typedef struct {
    fegl_dpy_t *dpy; uint32_t w, h; int is_win;
    void *gbm_surf;
    Window xwin; GC xgc; XImage *ximg; XShmSegmentInfo xshm; int use_xshm;
    fermi_prime_t prime;
} fegl_surf_t;

static fgl_ctx_t *g_fgl_cur = NULL;
static fegl_surf_t *g_fgl_surf = NULL;

fgl_ctx_t *fgl_get_current_ctx(void) { return g_fgl_cur; }
void       fgl_set_current_ctx(fgl_ctx_t *c) { g_fgl_cur = c; }

int fgl_flush_frame(fgl_ctx_t *c) {
    if (!c || !c->dirty) return 0;
    fermi_3d_state_t *st = (c->bound_fbo && c->fbos[c->bound_fbo].ready) ? &c->fbos[c->bound_fbo].st3d : &c->st3d;
    int rc = 0;
    if (c->n_cdraws > 0 || (c->n_queue == 0 && c->clear_mask))
        rc = fermi_3d_render_custom(c->gpu, st, c->cdraws, c->n_cdraws, c->clear_col, c->clear_mask, 1, NULL);
    else if (c->n_queue > 0)
        rc = fermi_3d_render(c->gpu, st, c->queue, c->n_queue, c->u_light, c->u_cam, c->clear_col, 1, NULL);
    c->n_queue = 0; c->n_cdraws = 0; c->scratch_vbo_pos = 0; c->scratch_ibo_pos = 0;
    c->clear_mask = 0; c->dirty = 0;
    if (c->bound_fbo) c->fbos[c->bound_fbo].dirty = 1;
    return rc;
}

void fgl_sync_fbo_to_tex(fgl_ctx_t *c, uint32_t fbo_id) {
    if (!c || fbo_id == 0 || fbo_id >= FGL_MAX_FBOS) return;
    fgl_fbo_t *f = &c->fbos[fbo_id];
    if (!f->ready || !f->dirty || !f->tex_id || f->tex_id >= FGL_MAX_OBJS) return;
    uint8_t *tmp = (uint8_t *)malloc((size_t)f->width * f->height * 4U);
    if (!tmp) return;
    fermi_3d_read_rgba(c->gpu, &f->st3d, tmp);
    uint32_t slot = 0;
    if (fermi_3d_upload_tex(c->gpu, &c->st3d, f->width, f->height, tmp, 1, &slot) == 0) {
        c->texs[f->tex_id].tex_slot = slot; c->texs[f->tex_id].valid = 1;
    }
    free(tmp); f->dirty = 0;
}

EGLDisplay eglGetDisplay(EGLNativeDisplayType native_display) {
    fegl_dpy_t *d = (fegl_dpy_t *)calloc(1, sizeof(*d));
    if (!d) return EGL_NO_DISPLAY;
    d->native = (void *)native_display;
    if (native_display) {
        if (*(const uint32_t *)native_display == FGBM_DEV_MAGIC) d->is_gbm = 1;
        else if (*(const void *const *)native_display == &wl_display_interface) d->is_wl = 1;
        else d->is_x11 = 1;
    }
    return (EGLDisplay)d;
}
EGLBoolean eglInitialize(EGLDisplay dpy, EGLint *maj, EGLint *min) { (void)dpy; if (maj) *maj = 1; if (min) *min = 4; return EGL_TRUE; }
EGLBoolean eglGetConfigs(EGLDisplay d, EGLConfig *cfgs, EGLint sz, EGLint *n) {
    (void)d; if (cfgs && sz >= 1) cfgs[0] = (EGLConfig)(uintptr_t)0xF3100002ULL; if (n) *n = 1; return EGL_TRUE;
}
EGLBoolean eglChooseConfig(EGLDisplay d, const EGLint *a, EGLConfig *c, EGLint sz, EGLint *n) { (void)a; return eglGetConfigs(d, c, sz, n); }
EGLBoolean eglGetConfigAttrib(EGLDisplay d, EGLConfig c, EGLint attr, EGLint *val) {
    (void)d; (void)c; if (!val) return EGL_FALSE;
    if (attr == EGL_RED_SIZE || attr == EGL_GREEN_SIZE || attr == EGL_BLUE_SIZE || attr == EGL_ALPHA_SIZE) *val = 8;
    else if (attr == EGL_DEPTH_SIZE) *val = 24;
    else if (attr == EGL_NATIVE_VISUAL_ID) *val = 0;
    else *val = 1;
    return EGL_TRUE;
}
EGLBoolean eglBindAPI(EGLenum api) { (void)api; return EGL_TRUE; }
EGLint     eglGetError(void) { return EGL_SUCCESS; }
const char *eglQueryString(EGLDisplay d, EGLint name) {
    (void)d; if (name == EGL_VENDOR) return "Fermi-Servigon";
    if (name == EGL_VERSION) return "1.5 Fermi-Servigon GF108M";
    if (name == EGL_CLIENT_APIS) return "OpenGL_ES OpenGL";
    if (name == EGL_EXTENSIONS) return "EGL_KHR_platform_gbm EGL_MESA_platform_gbm EGL_KHR_image_base EGL_EXT_image_dma_buf_import EGL_EXT_image_dma_buf_import_modifiers EGL_KHR_create_context EGL_KHR_surfaceless_context";
    return "";
}
__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *proc) {
    return (__eglMustCastToProperFunctionPointerType)(uintptr_t)dlsym(RTLD_DEFAULT, proc);
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig cfg, EGLNativeWindowType win, const EGLint *attribs) {
    (void)cfg; (void)attribs; fegl_dpy_t *d = (fegl_dpy_t *)dpy;
    fegl_surf_t *s = (fegl_surf_t *)calloc(1, sizeof(*s));
    if (!s) return EGL_NO_SURFACE;
    s->dpy = d; s->w = 640; s->h = 480; s->is_win = 1;
    if (d && d->is_gbm && win) {
        struct gbm_surface *gs = (struct gbm_surface *)(uintptr_t)win;
        if (gs->magic == FGBM_SURF_MAGIC) { s->gbm_surf = gs; s->w = gs->width; s->h = gs->height; }
    } else if (d && d->is_x11 && d->native && win) {
        Display *xd = (Display *)d->native; s->xwin = (Window)win;
        XWindowAttributes wa;
        if (XGetWindowAttributes(xd, s->xwin, &wa)) { s->w = (uint32_t)wa.width; s->h = (uint32_t)wa.height; }
        s->xgc = XCreateGC(xd, s->xwin, 0, NULL);
        if (XShmQueryExtension(xd)) {
            int scr = DefaultScreen(xd);
            s->ximg = XShmCreateImage(xd, DefaultVisual(xd, scr), (unsigned)DefaultDepth(xd, scr), ZPixmap, NULL, &s->xshm, s->w, s->h);
            size_t fsz = (size_t)s->w * s->h * 4U;
            if (s->ximg && (s->xshm.shmid = shmget(IPC_PRIVATE, fsz, IPC_CREAT | 0600)) >= 0) {
                s->xshm.shmaddr = s->ximg->data = (char *)shmat(s->xshm.shmid, NULL, 0);
                s->xshm.readOnly = False;
                if (XShmAttach(xd, &s->xshm)) { shmctl(s->xshm.shmid, IPC_RMID, NULL); s->use_xshm = 1; }
            }
        }
    }
    return (EGLSurface)s;
}
EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig cfg, const EGLint *attribs) {
    (void)cfg; fegl_surf_t *s = (fegl_surf_t *)calloc(1, sizeof(*s));
    if (!s) return EGL_NO_SURFACE;
    s->dpy = (fegl_dpy_t *)dpy; s->w = 640; s->h = 480;
    for (int i = 0; attribs && attribs[i] != EGL_NONE; i += 2) {
        if (attribs[i] == EGL_WIDTH) s->w = (uint32_t)attribs[i + 1];
        else if (attribs[i] == EGL_HEIGHT) s->h = (uint32_t)attribs[i + 1];
    }
    return (EGLSurface)s;
}
EGLBoolean eglQuerySurface(EGLDisplay d, EGLSurface surf, EGLint attr, EGLint *val) {
    (void)d; fegl_surf_t *s = (fegl_surf_t *)surf; if (!s || !val) return EGL_FALSE;
    if (attr == EGL_WIDTH) *val = (EGLint)s->w; else if (attr == EGL_HEIGHT) *val = (EGLint)s->h; else *val = 0;
    return EGL_TRUE;
}
EGLBoolean eglSwapInterval(EGLDisplay d, EGLint iv) { (void)d; (void)iv; return EGL_TRUE; }

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig cfg, EGLContext share, const EGLint *attribs) {
    (void)dpy; (void)cfg; (void)share; (void)attribs;
    const char *sock = getenv("FERMI_SOCK");
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    if (!gpu) return EGL_NO_CONTEXT;
    fermi_boost(gpu, 2U);
    fgl_ctx_t *c = (fgl_ctx_t *)calloc(1, sizeof(*c));
    if (!c) { fermi_close(gpu); return EGL_NO_CONTEXT; }
    c->gpu = gpu; c->flags = 4 | 8;
    c->next_buf = c->next_tex = c->next_fbo = c->next_shdr = c->next_prog = 1;
    const char *sdir = getenv("FERMI_SHADER_DIR");
    snprintf(c->shader_dir, sizeof(c->shader_dir), "%s", sdir ? sdir : FERMI_DEFAULT_DIST_DIR);
    c->u_light[0] = 0.45f; c->u_light[1] = 0.72f; c->u_light[2] = 0.53f;
    c->u_cam[0] = 0.0f; c->u_cam[1] = 1.4f; c->u_cam[2] = 3.8f;
    c->u_ambient = 0.18f; c->u_diffuse = 0.82f; c->u_specular = 0.85f; c->u_alpha = 1.0f;
    for (int d = 0; d < 16; d += 5) { c->u_mvp[d] = 1.0f; c->u_model[d] = 1.0f; }
    return (EGLContext)c;
}
EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx) {
    (void)dpy; (void)read; fgl_ctx_t *c = (fgl_ctx_t *)ctx; fegl_surf_t *s = (fegl_surf_t *)draw;
    if (c && s && (c->width != s->w || c->height != s->h)) {
        if (fermi_3d_init(c->gpu, &c->st3d, s->w, s->h, c->shader_dir) != 0) return EGL_FALSE;
        uint8_t wh[32 * 32 * 4]; memset(wh, 0xFF, sizeof(wh));
        fermi_3d_upload_tex(c->gpu, &c->st3d, 32, 32, wh, 1, &c->default_tex);
        c->width = s->w; c->height = s->h;
        free(c->read_cache); c->read_cache = (uint8_t *)malloc((size_t)s->w * s->h * 4U);
    }
    g_fgl_cur = c; g_fgl_surf = s; return EGL_TRUE;
}
EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    (void)dpy; if (!g_fgl_cur) return EGL_FALSE;
    if (fgl_flush_frame(g_fgl_cur) != 0) return EGL_FALSE;
    fegl_surf_t *s = (fegl_surf_t *)surface;
    if (s && s->gbm_surf) {
        if (fegl_swap_gbm_surface(g_fgl_cur, s->gbm_surf, &s->prime) != 0) return EGL_FALSE;
    } else if (s && s->is_win && s->use_xshm && s->dpy && s->dpy->native) {
        if (!s->prime.ready) fermi_prime_init(g_fgl_cur->gpu, &s->prime, s->w, s->w, s->h, 0, g_fgl_cur->shader_dir);
        fermi_prime_present_xrgb(g_fgl_cur->gpu, &s->prime, g_fgl_cur->st3d.fb_va, (uint32_t *)s->ximg->data);
        XShmPutImage((Display *)s->dpy->native, s->xwin, s->xgc, s->ximg, 0, 0, 0, 0, s->w, s->h, False);
        XFlush((Display *)s->dpy->native);
    }
    return EGL_TRUE;
}
EGLBoolean eglDestroyContext(EGLDisplay d, EGLContext ctx) {
    (void)d; fgl_ctx_t *c = (fgl_ctx_t *)ctx; if (!c) return EGL_TRUE;
    if (g_fgl_cur == c) g_fgl_cur = NULL;
    for (int i = 0; i < FGL_MAX_OBJS; i++) free(c->bufs[i].cpu_data);
    for (int i = 0; i < FGL_MAX_SHDRS; i++) { free(c->shdrs[i].src); free(c->shdrs[i].prog); }
    for (int i = 0; i < FGL_MAX_PROGS; i++) { free(c->progs[i].vp); free(c->progs[i].fp); }
    free(c->read_cache); fermi_close(c->gpu); free(c); return EGL_TRUE;
}
EGLBoolean eglDestroySurface(EGLDisplay d, EGLSurface surf) {
    (void)d; fegl_surf_t *s = (fegl_surf_t *)surf; if (!s) return EGL_TRUE;
    if (s->use_xshm && s->dpy && s->dpy->native) { XShmDetach((Display *)s->dpy->native, &s->xshm); s->ximg->data = NULL; XDestroyImage(s->ximg); shmdt(s->xshm.shmaddr); }
    if (s->xgc && s->dpy && s->dpy->native) XFreeGC((Display *)s->dpy->native, s->xgc);
    fermi_prime_fini(g_fgl_cur ? g_fgl_cur->gpu : NULL, &s->prime);
    free(s); return EGL_TRUE;
}
EGLBoolean eglTerminate(EGLDisplay dpy) { free(dpy); return EGL_TRUE; }

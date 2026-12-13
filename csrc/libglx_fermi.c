/* libglx_fermi.c - Drop-in GLX 1.4 + FFP sm_21 JIT + Live X11 XShm Presenter */
#define _GNU_SOURCE
#include "libgl_internal.h"
#include <GL/gl.h>
#include <GL/glx.h>

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

static fglx_ctx_t *g_glx_cur = NULL;
fglx_ctx_t *fglx_cur(void) { return g_glx_cur; }

static const char *FFP_VS =
    "attribute vec4 a_pos;\n"
    "attribute vec4 a_nrm;\n"
    "attribute vec4 a_col;\n"
    "uniform mat4 u_mvp;\n"
    "uniform mat4 u_mv;\n"
    "varying vec3 v_nrm;\n"
    "varying vec4 v_col;\n"
    "void main() {\n"
    "    v_nrm = normalize((u_mv * vec4(a_nrm.xyz, 0.0)).xyz);\n"
    "    v_col = a_col;\n"
    "    gl_Position = u_mvp * a_pos;\n"
    "}\n";

static const char *FFP_FS =
    "varying vec3 v_nrm;\n"
    "varying vec4 v_col;\n"
    "uniform vec4 u_light;\n"
    "uniform vec4 u_mat;\n"
    "uniform float u_lit;\n"
    "void main() {\n"
    "    vec3 N = normalize(v_nrm);\n"
    "    vec3 L = normalize(u_light.xyz);\n"
    "    float d = max(dot(N, L), 0.0);\n"
    "    vec3 lit = u_mat.xyz * (0.22 + 0.78 * d);\n"
    "    vec3 outc = mix(v_col.xyz, lit, u_lit);\n"
    "    gl_FragColor = vec4(outc, 1.0);\n"
    "}\n";

static int g_xshm_err = 0;
static int _xshm_eh(Display *d, XErrorEvent *e) { (void)d; (void)e; g_xshm_err = 1; return 0; }
static void _xshm_free(fglx_ctx_t *c) {
    if (c->use_xshm && c->dpy) {
        XShmDetach(c->dpy, &c->xshm);
        c->ximg->data = NULL;
        XDestroyImage(c->ximg);
        shmdt(c->xshm.shmaddr);
        c->use_xshm = 0; c->ximg = NULL;
    }
    if (c->xgc && c->dpy) { XFreeGC(c->dpy, c->xgc); c->xgc = NULL; }
}

static int _init_target(fglx_ctx_t *c, Display *dpy, Window win) {
    XWindowAttributes wa;
    uint32_t w = 300, h = 300;
    if (dpy && win && XGetWindowAttributes(dpy, win, &wa) && wa.width > 0 && wa.height > 0) {
        w = (uint32_t)wa.width; h = (uint32_t)wa.height;
    }
    uint32_t rt_w = (w + 15U) & ~15U;
    if (!c->st3d_ready || c->win_w != w || c->win_h != h) {
        if (fermi_3d_init(c->gpu, &c->st3d, rt_w, h, c->shader_dir) != 0) return -1;
        uint8_t wh[32 * 32 * 4]; memset(wh, 0xFF, sizeof(wh));
        fermi_3d_upload_tex(c->gpu, &c->st3d, 32, 32, wh, 1, &c->default_tex);
        c->win_w = w; c->win_h = h; c->rt_w = rt_w; c->st3d_ready = 1;
        free(c->raw_buf); c->raw_buf = (uint8_t *)malloc((size_t)rt_w * h * 4U);
        fermi_prime_fini(c->gpu, &c->prime);
        fermi_prime_init(c->gpu, &c->prime, rt_w, w, h, 0, c->shader_dir);
    }
    if (!c->ffp_vp_off) {
        fsc_prog_t *vp = (fsc_prog_t *)calloc(1, sizeof(*vp));
        fsc_prog_t *fp = (fsc_prog_t *)calloc(1, sizeof(*fp));
        if (vp && fp && fsc_compile_glsl(FFP_VS, FSC_STAGE_VP, NULL, vp) == 0 &&
            fsc_compile_glsl(FFP_FS, FSC_STAGE_FP, vp, fp) == 0) {
            fermi_load_code(c->gpu, vp->bin, vp->bytes, &c->ffp_vp_off);
            fermi_load_code(c->gpu, fp->bin, fp->bytes, &c->ffp_fp_off);
            c->ffp_vp_gpr = vp->gpr; c->ffp_fp_gpr = fp->gpr;
        } else { free(vp); free(fp); return -1; }
        free(vp); free(fp);
    }
    if (dpy && win && (!c->use_xshm || c->win != win || c->dpy != dpy)) {
        _xshm_free(c);
        c->dpy = dpy; c->win = win;
        c->xgc = XCreateGC(dpy, win, 0, NULL);
        if (XShmQueryExtension(dpy)) {
            int scr = DefaultScreen(dpy);
            c->ximg = XShmCreateImage(dpy, DefaultVisual(dpy, scr), (unsigned)DefaultDepth(dpy, scr),
                                      ZPixmap, NULL, &c->xshm, w, h);
            size_t fsz = (size_t)w * h * 4U;
            if (c->ximg && (c->xshm.shmid = shmget(IPC_PRIVATE, fsz, IPC_CREAT | 0666)) >= 0) {
                c->xshm.shmaddr = c->ximg->data = (char *)shmat(c->xshm.shmid, NULL, 0);
                c->xshm.readOnly = False;
                int (*old_eh)(Display *, XErrorEvent *) = XSetErrorHandler(_xshm_eh);
                g_xshm_err = 0;
                if (XShmAttach(dpy, &c->xshm)) { XSync(dpy, False); if (!g_xshm_err) c->use_xshm = 1; }
                XSetErrorHandler(old_eh);
                shmctl(c->xshm.shmid, IPC_RMID, NULL);
                if (!c->use_xshm) { shmdt(c->xshm.shmaddr); c->ximg->data = NULL; XDestroyImage(c->ximg); c->ximg = NULL; }
            }
        }
    }
    return 0;
}

int fglx_flush_frame(fglx_ctx_t *c) {
    if (!c || !c->dirty || !c->st3d_ready) return 0;
    if (c->core && c->n_draws == 0) return fgl_core_flush(c, 1);
    int rc = fermi_3d_render_custom(c->gpu, &c->st3d, c->draws, c->n_draws, c->clear_col, c->clear_mask, 1, NULL);
    c->n_draws = 0; c->imm_pos = 0; c->clear_mask = 0; c->dirty = 0;
    return rc;
}

Bool glXQueryVersion(Display *dpy, int *maj, int *min) { (void)dpy; if (maj) *maj = 1; if (min) *min = 4; return True; }
Bool glXQueryExtension(Display *dpy, int *eb, int *ev) { (void)dpy; if (eb) *eb = 0; if (ev) *ev = 0; return True; }
Bool glXIsDirect(Display *dpy, GLXContext ctx) { (void)dpy; (void)ctx; return True; }
const char *glXQueryExtensionsString(Display *dpy, int scr) {
    (void)dpy; (void)scr;
    return "GLX_ARB_get_proc_address GLX_ARB_create_context GLX_ARB_create_context_profile GLX_EXT_create_context_es2_profile";
}
const char *glXGetClientString(Display *dpy, int name) {
    (void)dpy; if (name == GLX_VENDOR) return "Fermi-Servigon";
    if (name == GLX_VERSION) return "1.4 Fermi-Servigon GF108M";
    return "";
}
void glXWaitGL(void) { fglx_flush_frame(g_glx_cur); }
void glXWaitX(void) {}
void (*glXGetProcAddress(const GLubyte *name))(void) { return (void (*)(void))(uintptr_t)dlsym(RTLD_DEFAULT, (const char *)name); }
void (*glXGetProcAddressARB(const GLubyte *name))(void) { return glXGetProcAddress(name); }

XVisualInfo *glXChooseVisual(Display *dpy, int scr, int *attribs) {
    (void)attribs;
    XVisualInfo tmpl; memset(&tmpl, 0, sizeof(tmpl));
    tmpl.screen = scr; tmpl.visualid = XVisualIDFromVisual(DefaultVisual(dpy, scr));
    int n = 0;
    return XGetVisualInfo(dpy, VisualScreenMask | VisualIDMask, &tmpl, &n);
}
GLXFBConfig *glXChooseFBConfig(Display *dpy, int scr, const int *attribs, int *nelem) {
    (void)dpy; (void)scr; (void)attribs;
    GLXFBConfig *out = (GLXFBConfig *)calloc(1, sizeof(GLXFBConfig));
    if (out) out[0] = (GLXFBConfig)(uintptr_t)0xF3200001ULL;
    if (nelem) *nelem = out ? 1 : 0;
    return out;
}
XVisualInfo *glXGetVisualFromFBConfig(Display *dpy, GLXFBConfig cfg) {
    (void)cfg; return glXChooseVisual(dpy, DefaultScreen(dpy), NULL);
}

GLXContext glXCreateContext(Display *dpy, XVisualInfo *vis, GLXContext share, Bool direct) {
    (void)dpy; (void)vis; (void)share; (void)direct;
    const char *sock = getenv("FERMI_SOCK");
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    if (!gpu) return NULL;
    fermi_boost(gpu, 2U);
    fglx_ctx_t *c = (fglx_ctx_t *)calloc(1, sizeof(*c));
    if (!c) { fermi_close(gpu); return NULL; }
    c->gpu = gpu; c->mat_mode = GL_MODELVIEW; c->flags = 4 | 8; c->next_list = 1;
    fglx_cm_ident(c->mv[0]); fglx_cm_ident(c->proj[0]);
    c->light0_pos[0] = 0.0f; c->light0_pos[1] = 0.0f; c->light0_pos[2] = 1.0f; c->light0_pos[3] = 0.0f;
    c->mat_col[0] = c->mat_col[1] = c->mat_col[2] = c->mat_col[3] = 0.8f;
    c->cur_col[0] = c->cur_col[1] = c->cur_col[2] = c->cur_col[3] = 1.0f;
    c->cur_nrm[2] = 1.0f;
    const char *sdir = getenv("FERMI_SHADER_DIR");
    snprintf(c->shader_dir, sizeof(c->shader_dir), "%s", sdir ? sdir : FERMI_DEFAULT_DIST_DIR);
    return (GLXContext)c;
}
GLXContext glXCreateNewContext(Display *dpy, GLXFBConfig cfg, int rt, GLXContext sh, Bool dir) {
    (void)cfg; (void)rt; return glXCreateContext(dpy, NULL, sh, dir);
}
Bool glXMakeCurrent(Display *dpy, GLXDrawable draw, GLXContext ctx) {
    fglx_ctx_t *c = (fglx_ctx_t *)ctx;
    if (!c) { g_glx_cur = NULL; return True; }
    if (_init_target(c, dpy, (Window)draw) != 0) return False;
    g_glx_cur = c; return True;
}
void glXSwapBuffers(Display *dpy, GLXDrawable draw) {
    (void)draw; fglx_ctx_t *c = g_glx_cur;
    if (!c || !c->st3d_ready) return;
    fglx_flush_frame(c);
    if (c->use_xshm && c->prime.ready && dpy) {
        fermi_prime_present_xrgb(c->gpu, &c->prime, c->st3d.fb_va, (uint32_t *)c->ximg->data);
        XShmPutImage(dpy, c->win, c->xgc, c->ximg, 0, 0, 0, 0, c->win_w, c->win_h, False);
        XFlush(dpy);
    }
}
void glXDestroyContext(Display *dpy, GLXContext ctx) {
    (void)dpy; fglx_ctx_t *c = (fglx_ctx_t *)ctx; if (!c) return;
    if (g_glx_cur == c) g_glx_cur = NULL;
    _xshm_free(c);
    fgl_core_destroy(c);
    fermi_prime_fini(c->gpu, &c->prime);
    free(c->raw_buf); free(c->rec_v);
    fermi_close(c->gpu); free(c);
}

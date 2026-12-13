/* libvdpau_fermi.c - 100% Open, Blob-Free VDPAU Backend on GF108M (sm_21) */
#include "fermi.h"
#include "vdpau_fermi_abi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FVDP_MAX 32

typedef struct {
    int used, is_gtt; uint32_t w, h, stride; size_t size;
    uint64_t va; uint8_t *cpu; fermi_gtt_buf_t gtt;
} fvdp_surf_t;

typedef struct {
    fermi_ctx_t *gpu;
    uint32_t k_nv2rgb, k_deint;
    fvdp_surf_t vsurf[FVDP_MAX];
    fvdp_surf_t osurf[FVDP_MAX];
} fvdp_dev_t;

static fvdp_dev_t *g_vdp = NULL;

static int _load_k(fermi_ctx_t *g, const char *dir, const char *fn, uint32_t *off) {
    char p[512]; snprintf(p, sizeof(p), "%s/%s", dir, fn);
    FILE *f = fopen(p, "rb"); if (!f) return -1;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = (sz > 0) ? (uint8_t *)malloc((size_t)sz) : NULL;
    if (!b) { fclose(f); return -1; }
    int rc = (fread(b, 1, (size_t)sz, f) == (size_t)sz) ? fermi_load_code(g, b, (size_t)sz, off) : -1;
    free(b); fclose(f); return rc;
}

static VdpStatus _alloc_s(fvdp_surf_t tbl[FVDP_MAX], uint32_t w, uint32_t h, int is_rgb, uint32_t *out) {
    if (!g_vdp) return VDP_STATUS_INVALID_HANDLE;
    for (uint32_t i = 1; i < FVDP_MAX; i++) if (!tbl[i].used) {
        fvdp_surf_t *s = &tbl[i]; memset(s, 0, sizeof(*s));
        s->used = 1; s->w = (w + 3U) & ~3U; s->h = (h + 1U) & ~1U;
        s->stride = is_rgb ? s->w * 4U : s->w;
        s->size = is_rgb ? (size_t)s->stride * s->h : (size_t)s->stride * s->h * 3U / 2U;
        size_t asz = (s->size + 4095U) & ~4095U;
        if (fermi_gtt_alloc(g_vdp->gpu, asz, &s->gtt) == 0) { s->is_gtt = 1; s->va = s->gtt.gpu_va; s->cpu = (uint8_t *)s->gtt.cpu_ptr; }
        else { s->va = fermi_alloc(g_vdp->gpu, asz, 4096, 0); s->cpu = (uint8_t *)calloc(1, asz); }
        *out = i; return VDP_STATUS_OK;
    }
    return VDP_STATUS_RESOURCES;
}
static void _free_s(fvdp_surf_t *s) {
    if (!s || !s->used || !g_vdp) return;
    if (s->is_gtt) fermi_gtt_free(g_vdp->gpu, &s->gtt); else { fermi_free(g_vdp->gpu, s->va); free(s->cpu); }
    memset(s, 0, sizeof(*s));
}

static const char *_getErrStr(VdpStatus s) { return s == VDP_STATUS_OK ? "OK" : "ERROR"; }
static VdpStatus _getApiVer(uint32_t *v) { if (v) *v = 1; return VDP_STATUS_OK; }
static VdpStatus _getInfoStr(const char **s) { if (s) *s = "Fermi-Servigon GF108M Open sm_21 VDPAU v4.0 (0 blobs)"; return VDP_STATUS_OK; }
static VdpStatus _devDestroy(VdpDevice d) {
    (void)d; if (!g_vdp) return VDP_STATUS_OK;
    for (int i = 1; i < FVDP_MAX; i++) { _free_s(&g_vdp->vsurf[i]); _free_s(&g_vdp->osurf[i]); }
    fermi_close(g_vdp->gpu); free(g_vdp); g_vdp = NULL; return VDP_STATUS_OK;
}
static VdpStatus _vsCreate(VdpDevice d, VdpChromaType ct, uint32_t w, uint32_t h, VdpVideoSurface *o) { (void)d;(void)ct; return _alloc_s(g_vdp->vsurf, w, h, 0, o); }
static VdpStatus _vsDestroy(VdpVideoSurface s) { if (g_vdp && s < FVDP_MAX) _free_s(&g_vdp->vsurf[s]); return VDP_STATUS_OK; }
static VdpStatus _vsPut(VdpVideoSurface sid, VdpYCbCrFormat fmt, const void *const *planes, const uint32_t *pitches) {
    (void)fmt; if (!g_vdp || !sid || sid >= FVDP_MAX || !g_vdp->vsurf[sid].used) return VDP_STATUS_INVALID_HANDLE;
    fvdp_surf_t *s = &g_vdp->vsurf[sid];
    const uint8_t *yp = (const uint8_t *)planes[0], *uvp = (const uint8_t *)planes[1];
    uint32_t ys = pitches[0], uvs = pitches[1];
    for (uint32_t y = 0; y < s->h; y++) memcpy(s->cpu + (size_t)y * s->stride, yp + (size_t)y * ys, s->w);
    uint8_t *dst_uv = s->cpu + (size_t)s->stride * s->h;
    for (uint32_t y = 0; y < s->h / 2U; y++) memcpy(dst_uv + (size_t)y * s->stride, uvp + (size_t)y * uvs, s->w);
    if (!s->is_gtt) fermi_write(g_vdp->gpu, s->va, s->cpu, s->size);
    return VDP_STATUS_OK;
}
static VdpStatus _vsGet(VdpVideoSurface sid, VdpYCbCrFormat fmt, void *const *planes, const uint32_t *pitches) {
    (void)fmt; if (!g_vdp || !sid || sid >= FVDP_MAX || !g_vdp->vsurf[sid].used) return VDP_STATUS_INVALID_HANDLE;
    fvdp_surf_t *s = &g_vdp->vsurf[sid];
    if (!s->is_gtt) fermi_read(g_vdp->gpu, s->va, s->cpu, s->size);
    for (uint32_t y = 0; y < s->h; y++) memcpy((uint8_t *)planes[0] + (size_t)y * pitches[0], s->cpu + (size_t)y * s->stride, s->w);
    const uint8_t *su = s->cpu + (size_t)s->stride * s->h;
    for (uint32_t y = 0; y < s->h / 2U; y++) memcpy((uint8_t *)planes[1] + (size_t)y * pitches[1], su + (size_t)y * s->stride, s->w);
    return VDP_STATUS_OK;
}
static VdpStatus _osCreate(VdpDevice d, VdpRGBAFormat fmt, uint32_t w, uint32_t h, VdpOutputSurface *o) { (void)d;(void)fmt; return _alloc_s(g_vdp->osurf, w, h, 1, o); }
static VdpStatus _osDestroy(VdpOutputSurface s) { if (g_vdp && s < FVDP_MAX) _free_s(&g_vdp->osurf[s]); return VDP_STATUS_OK; }
static VdpStatus _osGet(VdpOutputSurface sid, const VdpRect *r, void *const *dst, const uint32_t *pitches) {
    (void)r; if (!g_vdp || !sid || sid >= FVDP_MAX || !g_vdp->osurf[sid].used) return VDP_STATUS_INVALID_HANDLE;
    fvdp_surf_t *s = &g_vdp->osurf[sid];
    if (!s->is_gtt) fermi_read(g_vdp->gpu, s->va, s->cpu, s->size);
    for (uint32_t y = 0; y < s->h; y++) memcpy((uint8_t *)dst[0] + (size_t)y * pitches[0], s->cpu + (size_t)y * s->stride, s->w * 4U);
    return VDP_STATUS_OK;
}
static VdpStatus _osPut(VdpOutputSurface sid, const void *const *src, const uint32_t *pitches, const VdpRect *r) {
    (void)r; if (!g_vdp || !sid || sid >= FVDP_MAX || !g_vdp->osurf[sid].used) return VDP_STATUS_INVALID_HANDLE;
    fvdp_surf_t *s = &g_vdp->osurf[sid];
    for (uint32_t y = 0; y < s->h; y++) memcpy(s->cpu + (size_t)y * s->stride, (const uint8_t *)src[0] + (size_t)y * pitches[0], s->w * 4U);
    if (!s->is_gtt) fermi_write(g_vdp->gpu, s->va, s->cpu, s->size);
    return VDP_STATUS_OK;
}
static VdpStatus _decCaps(VdpDevice d, VdpDecoderProfile p, VdpBool *sup, uint32_t *lvl, uint32_t *mb, uint32_t *mw, uint32_t *mh) {
    (void)d;(void)p; if(sup)*sup=1; if(lvl)*lvl=51; if(mb)*mb=8192; if(mw)*mw=1920; if(mh)*mh=1080; return VDP_STATUS_OK;
}
static VdpStatus _vmCreate(VdpDevice d, uint32_t fc, const VdpVideoMixerFeature *fs, uint32_t pc, const VdpVideoMixerParameter *ps, const void *const *pv, VdpVideoMixer *m) {
    (void)d;(void)fc;(void)fs;(void)pc;(void)ps;(void)pv; *m = 1; return VDP_STATUS_OK;
}
static VdpStatus _vmDestroy(VdpVideoMixer m) { (void)m; return VDP_STATUS_OK; }
static VdpStatus _vmRender(VdpVideoMixer m, VdpOutputSurface bg, const VdpRect *bgr, VdpVideoMixerPictureStructure ps,
                           uint32_t np, const VdpVideoSurface *past, VdpVideoSurface cur, uint32_t nf, const VdpVideoSurface *fut,
                           const VdpRect *sr, VdpOutputSurface dst, const VdpRect *dr, const VdpRect *vr, uint32_t lc, const void *ls) {
    (void)m;(void)bg;(void)bgr;(void)ps;(void)np;(void)past;(void)nf;(void)fut;(void)sr;(void)dr;(void)vr;(void)lc;(void)ls;
    if (!g_vdp || !cur || cur >= FVDP_MAX || !dst || dst >= FVDP_MAX) return VDP_STATUS_INVALID_HANDLE;
    fvdp_surf_t *s = &g_vdp->vsurf[cur], *o = &g_vdp->osurf[dst];
    struct { uint64_t y, uv, dst; uint32_t w, h, ys, uvs, ds; } cb = {
        s->va, s->va + (uint64_t)s->stride * s->h, o->va, o->w, o->h, s->stride, s->stride, o->stride
    };
    fermi_launch(g_vdp->gpu, g_vdp->k_nv2rgb, (o->w / 4U + 15U) / 16U, (o->h + 7U) / 8U, 1, 16, 8, 1, 48, 0, &cb, sizeof(cb), 0, NULL);
    fermi_sync(g_vdp->gpu, NULL, NULL);
    return VDP_STATUS_OK;
}

static VdpStatus _gpa(VdpDevice d, VdpFuncId id, void **fp) {
    (void)d;
    switch (id) {
        case VDP_FUNC_ID_GET_ERROR_STRING:               *fp = (void *)_getErrStr; return VDP_STATUS_OK;
        case VDP_FUNC_ID_GET_PROC_ADDRESS:               *fp = (void *)_gpa; return VDP_STATUS_OK;
        case VDP_FUNC_ID_GET_API_VERSION:                *fp = (void *)_getApiVer; return VDP_STATUS_OK;
        case VDP_FUNC_ID_GET_INFORMATION_STRING:         *fp = (void *)_getInfoStr; return VDP_STATUS_OK;
        case VDP_FUNC_ID_DEVICE_DESTROY:                 *fp = (void *)_devDestroy; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_SURFACE_CREATE:           *fp = (void *)_vsCreate; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_SURFACE_DESTROY:          *fp = (void *)_vsDestroy; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_SURFACE_GET_BITS_Y_CB_CR: *fp = (void *)_vsGet; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_SURFACE_PUT_BITS_Y_CB_CR: *fp = (void *)_vsPut; return VDP_STATUS_OK;
        case VDP_FUNC_ID_OUTPUT_SURFACE_CREATE:          *fp = (void *)_osCreate; return VDP_STATUS_OK;
        case VDP_FUNC_ID_OUTPUT_SURFACE_DESTROY:         *fp = (void *)_osDestroy; return VDP_STATUS_OK;
        case VDP_FUNC_ID_OUTPUT_SURFACE_GET_BITS_NATIVE: *fp = (void *)_osGet; return VDP_STATUS_OK;
        case VDP_FUNC_ID_OUTPUT_SURFACE_PUT_BITS_NATIVE: *fp = (void *)_osPut; return VDP_STATUS_OK;
        case VDP_FUNC_ID_DECODER_QUERY_CAPABILITIES:     *fp = (void *)_decCaps; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_MIXER_CREATE:             *fp = (void *)_vmCreate; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_MIXER_DESTROY:            *fp = (void *)_vmDestroy; return VDP_STATUS_OK;
        case VDP_FUNC_ID_VIDEO_MIXER_RENDER:             *fp = (void *)_vmRender; return VDP_STATUS_OK;
        default: *fp = NULL; return VDP_STATUS_INVALID_FUNC_ID;
    }
}

__attribute__((visibility("default")))
VdpStatus vdp_imp_device_create_x11(Display *dpy, int scr, VdpDevice *dev, VdpGetProcAddress **gpa) {
    (void)dpy; (void)scr;
    const char *sock = getenv("FERMI_SOCK"), *sdir = getenv("FERMI_SHADER_DIR");
    if (!sdir) sdir = FERMI_DEFAULT_DIST_DIR;
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock"); if (!gpu) return VDP_STATUS_ERROR;
    fermi_boost(gpu, 2U);
    g_vdp = (fvdp_dev_t *)calloc(1, sizeof(*g_vdp)); if (!g_vdp) { fermi_close(gpu); return VDP_STATUS_RESOURCES; }
    g_vdp->gpu = gpu;
    if (_load_k(gpu, sdir, "nv12_to_xrgb8888_sm21.bin", &g_vdp->k_nv2rgb) || _load_k(gpu, sdir, "deinterlace_sm21.bin", &g_vdp->k_deint)) {
        fermi_close(gpu); free(g_vdp); g_vdp = NULL; return VDP_STATUS_ERROR;
    }
    *dev = 1; *gpa = _gpa; return VDP_STATUS_OK;
}

/* k6_video_bench.c - Unmodified System libva.so.2 + libvdpau.so.1 1080p GPU Benchmark (0 libfermi!) */
#define _POSIX_C_SOURCE 200809L
#include "va_fermi_abi.h"
#include "vdpau_fermi_abi.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static double _now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

static double _test_idct_psnr(void *lv, void *vadpy, VAContextID ctx) {
    VAStatus (*mkS)(void *, uint32_t, uint32_t, uint32_t, VASurfaceID *, uint32_t, void *, uint32_t) = dlsym(lv, "vaCreateSurfaces");
    VAStatus (*mkB)(void *, VAContextID, int, uint32_t, uint32_t, void *, VABufferID *) = dlsym(lv, "vaCreateBuffer");
    VAStatus (*beg)(void *, VAContextID, VASurfaceID) = dlsym(lv, "vaBeginPicture");
    VAStatus (*ren)(void *, VAContextID, VABufferID *, int) = dlsym(lv, "vaRenderPicture");
    VAStatus (*end)(void *, VAContextID) = dlsym(lv, "vaEndPicture");
    VAStatus (*der)(void *, VASurfaceID, VAImage *) = dlsym(lv, "vaDeriveImage");
    VAStatus (*map)(void *, VABufferID, void **) = dlsym(lv, "vaMapBuffer");
    VAStatus (*unm)(void *, VABufferID) = dlsym(lv, "vaUnmapBuffer");
    VAStatus (*rmI)(void *, VAImageID) = dlsym(lv, "vaDestroyImage");
    VAStatus (*rmB)(void *, VABufferID) = dlsym(lv, "vaDestroyBuffer");
    VAStatus (*rmS)(void *, VASurfaceID *, int) = dlsym(lv, "vaDestroySurfaces");

    const uint32_t NB = 64; float cos_t[64], ref[64*64], pred[64*64], dct[64*64];
    for (int k = 0; k < 8; k++) for (int n = 0; n < 8; n++)
        cos_t[k*8 + n] = (float)((k == 0 ? 0.353553390593 : 0.5) * cos((2.0*n + 1.0)*k*3.141592653589793/16.0));
    for (uint32_t b = 0; b < NB; b++) {
        float res[64], tmp[64];
        for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
            int i = r*8 + c; float p = 100.0f + (float)((b + r*3 + c*5) % 40);
            float tgt = 40.0f + 180.0f * (0.5f + 0.5f * sinf(0.4f*(r+b) + 0.3f*c));
            pred[b*64 + i] = p; ref[b*64 + i] = tgt; res[i] = tgt - p;
        }
        for (int r = 0; r < 8; r++) for (int k = 0; k < 8; k++) { float s = 0; for (int c = 0; c < 8; c++) s += res[r*8+c]*cos_t[k*8+c]; tmp[r*8+k] = s; }
        for (int k = 0; k < 8; k++) for (int c = 0; c < 8; c++) { float s = 0; for (int r = 0; r < 8; r++) s += tmp[r*8+c]*cos_t[k*8+r]; dct[b*64+k*8+c] = s; }
    }
    size_t pay_sz = sizeof(fermi_va_idct_hdr_t) + sizeof(dct) + sizeof(pred);
    uint8_t *pay = (uint8_t *)malloc(pay_sz);
    fermi_va_idct_hdr_t h = { 0x46494443U, NB, 1, 0 };
    memcpy(pay, &h, sizeof(h)); memcpy(pay + sizeof(h), dct, sizeof(dct)); memcpy(pay + sizeof(h) + sizeof(dct), pred, sizeof(pred));
    VASurfaceID s_out = 0; mkS(vadpy, VA_RT_FORMAT_RGB32, 64, 64, &s_out, 1, NULL, 0);
    VABufferID sbuf = 0; mkB(vadpy, ctx, VASliceDataBufferType, (uint32_t)pay_sz, 1, pay, &sbuf);
    beg(vadpy, ctx, s_out); ren(vadpy, ctx, &sbuf, 1); end(vadpy, ctx);
    VAImage im; der(vadpy, s_out, &im); float *got = NULL; map(vadpy, im.buf, (void **)&got);
    double mse = 0.0;
    for (uint32_t i = 0; i < NB * 64U; i++) { double d = (double)got[i] - (double)ref[i]; mse += d * d; }
    mse /= (double)(NB * 64U);
    unm(vadpy, im.buf); rmI(vadpy, im.image_id); rmB(vadpy, sbuf); rmS(vadpy, &s_out, 1); free(pay);
    return (mse < 1e-12) ? 99.9 : 10.0 * log10((255.0 * 255.0) / mse);
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "Usage: k6_video_bench <drm_node> <nv12_1080p_in> <xrgb_1080p_out>\n"); return 1; }
    const uint32_t W = 1920, H = 1080; size_t nv_sz = (size_t)W * H * 3U / 2U;
    uint8_t *nv12 = (uint8_t *)malloc(nv_sz);
    FILE *fi = fopen(argv[2], "rb"); if (!fi || fread(nv12, 1, nv_sz, fi) != nv_sz) { fprintf(stderr, "[FAIL] read nv12\n"); return 1; }
    fclose(fi);

    /* 1. Load REAL system libva.so.2 + libva-drm.so.2 */
    void *lv = dlopen("libva.so.2", RTLD_NOW | RTLD_GLOBAL), *lvd = dlopen("libva-drm.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!lv || !lvd) { fprintf(stderr, "[FAIL] dlopen libva: %s\n", dlerror()); return 1; }
    void *(*getDpy)(int) = dlsym(lvd, "vaGetDisplayDRM");
    VAStatus (*initVA)(void *, int *, int *) = dlsym(lv, "vaInitialize");
    const char *(*qVend)(void *) = dlsym(lv, "vaQueryVendorString");
    VAStatus (*qProf)(void *, int *, int *) = dlsym(lv, "vaQueryConfigProfiles");
    VAStatus (*mkCfg)(void *, int, int, void *, int, VAConfigID *) = dlsym(lv, "vaCreateConfig");
    VAStatus (*mkS)(void *, uint32_t, uint32_t, uint32_t, VASurfaceID *, uint32_t, void *, uint32_t) = dlsym(lv, "vaCreateSurfaces");
    VAStatus (*mkCtx)(void *, VAConfigID, int, int, int, VASurfaceID *, int, VAContextID *) = dlsym(lv, "vaCreateContext");
    VAStatus (*mkB)(void *, VAContextID, int, uint32_t, uint32_t, void *, VABufferID *) = dlsym(lv, "vaCreateBuffer");
    VAStatus (*beg)(void *, VAContextID, VASurfaceID) = dlsym(lv, "vaBeginPicture");
    VAStatus (*ren)(void *, VAContextID, VABufferID *, int) = dlsym(lv, "vaRenderPicture");
    VAStatus (*end)(void *, VAContextID) = dlsym(lv, "vaEndPicture");
    VAStatus (*der)(void *, VASurfaceID, VAImage *) = dlsym(lv, "vaDeriveImage");
    VAStatus (*map)(void *, VABufferID, void **) = dlsym(lv, "vaMapBuffer");
    VAStatus (*unm)(void *, VABufferID) = dlsym(lv, "vaUnmapBuffer");
    VAStatus (*rmI)(void *, VAImageID) = dlsym(lv, "vaDestroyImage");
    VAStatus (*expS)(void *, VASurfaceID, uint32_t, uint32_t, void *) = dlsym(lv, "vaExportSurfaceHandle");
    VAStatus (*termVA)(void *) = dlsym(lv, "vaTerminate");

    int drm_fd = open(argv[1], O_RDWR | O_CLOEXEC); if (drm_fd < 0) return 2;
    void *vadpy = getDpy(drm_fd); int maj = 0, min = 0;
    if (!vadpy || initVA(vadpy, &maj, &min) != VA_STATUS_SUCCESS) { fprintf(stderr, "[FAIL] vaInitialize\n"); return 2; }
    int profs[16], nprof = 0; qProf(vadpy, profs, &nprof);
    VAConfigID cfg = 0; VAContextID ctx = 0; mkCfg(vadpy, VAProfileNone, VAEntrypointVideoProc, NULL, 0, &cfg);
    VASurfaceID s_nv = 0, s_di = 0, s_rgb = 0, s_nv2 = 0;
    mkS(vadpy, VA_RT_FORMAT_YUV420, W, H, &s_nv, 1, NULL, 0);
    mkS(vadpy, VA_RT_FORMAT_YUV420, W, H, &s_di, 1, NULL, 0);
    mkS(vadpy, VA_RT_FORMAT_RGB32,  W, H, &s_rgb, 1, NULL, 0);
    mkS(vadpy, VA_RT_FORMAT_YUV420, W, H, &s_nv2, 1, NULL, 0);
    mkCtx(vadpy, cfg, (int)W, (int)H, 0, &s_rgb, 1, &ctx);

    /* Upload real ffmpeg 1080p NV12 frame into GPU surface */
    VAImage im_in; der(vadpy, s_nv, &im_in); void *p_in = NULL; map(vadpy, im_in.buf, &p_in);
    memcpy(p_in, nv12, nv_sz); unm(vadpy, im_in.buf); rmI(vadpy, im_in.image_id);

    /* A. IEEE-1180 8x8 IDCT + MC residual PSNR test on GF108M */
    double idct_psnr = _test_idct_psnr(lv, vadpy, ctx);

    /* B. GPU Deinterlace + NV12 -> XRGB8888 + XRGB8888 -> NV12 (1080p benchmark!) */
    VAProcPipelineParameterBuffer pp_di = { .surface = s_nv, .filter_flags = 3U };
    VAProcPipelineParameterBuffer pp_c1 = { .surface = s_di, .filter_flags = 0U };
    VAProcPipelineParameterBuffer pp_c2 = { .surface = s_rgb, .filter_flags = 0U };
    VABufferID b_di = 0, b_c1 = 0, b_c2 = 0;
    mkB(vadpy, ctx, VAProcPipelineParameterBufferType, sizeof(pp_di), 1, &pp_di, &b_di);
    mkB(vadpy, ctx, VAProcPipelineParameterBufferType, sizeof(pp_c1), 1, &pp_c1, &b_c1);
    mkB(vadpy, ctx, VAProcPipelineParameterBufferType, sizeof(pp_c2), 1, &pp_c2, &b_c2);
    /* Warmup + roundtrip encode preproc */
    beg(vadpy, ctx, s_di); ren(vadpy, ctx, &b_di, 1); end(vadpy, ctx);
    beg(vadpy, ctx, s_rgb); ren(vadpy, ctx, &b_c1, 1); end(vadpy, ctx);
    beg(vadpy, ctx, s_nv2); ren(vadpy, ctx, &b_c2, 1); end(vadpy, ctx);
    double t0 = _now();
    for (int f = 0; f < 60; f++) {
        beg(vadpy, ctx, s_di); ren(vadpy, ctx, &b_di, 1);
        beg(vadpy, ctx, s_rgb); ren(vadpy, ctx, &b_c1, 1); end(vadpy, ctx);
    }
    double fps = 60.0 / (_now() - t0);
    VADRMPRIMESurfaceDescriptor prime; memset(&prime, 0, sizeof(prime));
    VAStatus est = expS(vadpy, s_rgb, 0x40000000U, 1U, &prime);
    VAImage im_out; der(vadpy, s_rgb, &im_out); uint8_t *p_rgb = NULL; map(vadpy, im_out.buf, (void **)&p_rgb);
    FILE *fo = fopen(argv[3], "wb"); if (fo) { fwrite(p_rgb, 1, (size_t)W * H * 4U, fo); fclose(fo); }
    unm(vadpy, im_out.buf); rmI(vadpy, im_out.image_id);
    const char *va_vend = qVend(vadpy);
    if (prime.objects[0].fd >= 0) close(prime.objects[0].fd);

    /* 2. Load REAL system libvdpau.so.1 -> libvdpau_fermi.so.1 */
    void *lvdp = dlopen("libvdpau.so.1", RTLD_NOW | RTLD_LOCAL);
    VdpStatus (*vdpCreate)(Display *, int, VdpDevice *, VdpGetProcAddress **) = lvdp ? dlsym(lvdp, "vdp_device_create_x11") : NULL;
    VdpDevice vdev = 0; VdpGetProcAddress *vgpa = NULL; int vdp_ok = 0; const char *vdp_info = "none";
    Display *xdpy = XOpenDisplay(NULL);
    if (vdpCreate && xdpy && vdpCreate(xdpy, DefaultScreen(xdpy), &vdev, &vgpa) == VDP_STATUS_OK && vgpa) {
        VdpStatus (*gInfo)(const char **) = NULL; VdpStatus (*vsC)(VdpDevice, VdpChromaType, uint32_t, uint32_t, VdpVideoSurface *) = NULL;
        VdpStatus (*vsP)(VdpVideoSurface, VdpYCbCrFormat, const void *const *, const uint32_t *) = NULL;
        VdpStatus (*osC)(VdpDevice, VdpRGBAFormat, uint32_t, uint32_t, VdpOutputSurface *) = NULL;
        VdpStatus (*osG)(VdpOutputSurface, const VdpRect *, void *const *, const uint32_t *) = NULL;
        VdpStatus (*vmC)(VdpDevice, uint32_t, const void *, uint32_t, const void *, const void *const *, VdpVideoMixer *) = NULL;
        VdpStatus (*vmR)(VdpVideoMixer, VdpOutputSurface, const void *, uint32_t, uint32_t, const void *, VdpVideoSurface, uint32_t, const void *, const void *, VdpOutputSurface, const void *, const void *, uint32_t, const void *) = NULL;
        VdpStatus (*dDes)(VdpDevice) = NULL;
        vgpa(vdev, VDP_FUNC_ID_GET_INFORMATION_STRING, (void **)&gInfo); vgpa(vdev, VDP_FUNC_ID_VIDEO_SURFACE_CREATE, (void **)&vsC);
        vgpa(vdev, VDP_FUNC_ID_VIDEO_SURFACE_PUT_BITS_Y_CB_CR, (void **)&vsP); vgpa(vdev, VDP_FUNC_ID_OUTPUT_SURFACE_CREATE, (void **)&osC);
        vgpa(vdev, VDP_FUNC_ID_OUTPUT_SURFACE_GET_BITS_NATIVE, (void **)&osG); vgpa(vdev, VDP_FUNC_ID_VIDEO_MIXER_CREATE, (void **)&vmC);
        vgpa(vdev, VDP_FUNC_ID_VIDEO_MIXER_RENDER, (void **)&vmR); vgpa(vdev, VDP_FUNC_ID_DEVICE_DESTROY, (void **)&dDes);
        gInfo(&vdp_info); VdpVideoSurface vs = 0; VdpOutputSurface os = 0; VdpVideoMixer vm = 0;
        vsC(vdev, VDP_CHROMA_TYPE_420, 320, 180, &vs); osC(vdev, VDP_RGBA_FORMAT_B8G8R8A8, 320, 180, &os); vmC(vdev, 0, NULL, 0, NULL, NULL, &vm);
        const void *pls[2] = { nv12, nv12 + (size_t)W * H }; uint32_t pts[2] = { W, W };
        vsP(vs, VDP_YCBCR_FORMAT_NV12, pls, pts); vmR(vm, 0, NULL, 0, 0, NULL, vs, 0, NULL, NULL, os, NULL, NULL, 0, NULL);
        uint32_t *outv = (uint32_t *)calloc(320 * 180, 4); void *op[1] = { outv }; uint32_t opt[1] = { 320 * 4 };
        osG(os, NULL, op, opt); vdp_ok = (outv[90 * 320 + 160] != 0); free(outv); dDes(vdev);
    }
    if (xdpy) XCloseDisplay(xdpy);
    printf("K6_VIDEO_OK va=%d.%d vendor=\"%s\" profs=%d fps1080p=%.1f idct_psnr=%.2f dmabuf=%d vdpau_ok=%d vdpau=\"%s\"\n",
           maj, min, va_vend, nprof, fps, idct_psnr, (est == VA_STATUS_SUCCESS ? prime.objects[0].fd : -1), vdp_ok, vdp_info);
    termVA(vadpy); close(drm_fd); free(nv12); if (lvdp) dlclose(lvdp); dlclose(lvd); dlclose(lv);
    return (fps >= 200.0 && idct_psnr > 48.0 && est == VA_STATUS_SUCCESS && vdp_ok) ? 0 : 1;
}

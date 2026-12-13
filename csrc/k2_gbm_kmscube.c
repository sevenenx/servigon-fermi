/* k2_gbm_kmscube.c - Unmodified -ldrm -lgbm -lEGL -lGLESv2 Zero-Copy DMA-BUF + KMS Test */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <drm/drm_fourcc.h>
#include <fcntl.h>
#include <gbm.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

static double _now_s(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static uint32_t _prop(int fd, uint32_t id, uint32_t type, const char *name) {
    drmModeObjectPropertiesPtr ps = drmModeObjectGetProperties(fd, id, type);
    if (!ps) return 0;
    uint32_t r = 0;
    for (uint32_t i = 0; i < ps->count_props && !r; i++) {
        drmModePropertyPtr p = drmModeGetProperty(fd, ps->props[i]);
        if (p) { if (strcmp(p->name, name) == 0) r = p->prop_id; drmModeFreeProperty(p); }
    }
    drmModeFreeObjectProperties(ps);
    return r;
}

static void _fb_destroy(struct gbm_bo *bo, void *data) {
    uint32_t fb = (uint32_t)(uintptr_t)data;
    if (fb) drmModeRmFB(gbm_device_get_fd(gbm_bo_get_device(bo)), fb);
}

static uint32_t _bo_fb(int fd, struct gbm_bo *bo) {
    uint32_t fb = (uint32_t)(uintptr_t)gbm_bo_get_user_data(bo);
    if (fb) return fb;
    uint32_t hs[4] = { gbm_bo_get_handle(bo).u32, 0, 0, 0 };
    uint32_t ps[4] = { gbm_bo_get_stride(bo), 0, 0, 0 }, os[4] = { 0 };
    if (drmModeAddFB2(fd, gbm_bo_get_width(bo), gbm_bo_get_height(bo), DRM_FORMAT_XRGB8888, hs, ps, os, &fb, 0) != 0)
        return 0;
    gbm_bo_set_user_data(bo, (void *)(uintptr_t)fb, _fb_destroy);
    return fb;
}

static GLuint _build_prog(const char *vs, const char *fs) {
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(v, 1, &vs, NULL); glCompileShader(v);
    glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
    GLuint p = glCreateProgram(); glAttachShader(p, v); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos"); glBindAttribLocation(p, 1, "a_uv");
    glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
    return p;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s /dev/dri/card0\n", argv[0]); return 1; }
    int fd = open(argv[1], O_RDWR | O_CLOEXEC);
    if (fd < 0) { perror("open drm"); return 2; }
    drmSetClientCap(fd, DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1);
    drmSetClientCap(fd, DRM_CLIENT_CAP_ATOMIC, 1);
    drmModeResPtr res = drmModeGetResources(fd);
    drmModeConnectorPtr conn = drmModeGetConnector(fd, res->connectors[0]);
    drmModePlaneResPtr pres = drmModeGetPlaneResources(fd);
    drmModeModeInfo mode = conn->modes[0];
    for (int i = 0; i < conn->count_modes; i++)
        if (conn->modes[i].hdisplay == 640 && conn->modes[i].vdisplay == 480) { mode = conn->modes[i]; break; }
    uint32_t w = mode.hdisplay, h = mode.vdisplay;
    uint32_t crtc_id = res->crtcs[0], conn_id = conn->connector_id, plane_id = pres->planes[0];

    struct gbm_device *gbm = gbm_create_device(fd);
    if (!gbm || strcmp(gbm_device_get_backend_name(gbm), "fermi") != 0) return 3;
    struct gbm_surface *gs = gbm_surface_create(gbm, w, h, GBM_FORMAT_XRGB8888,
                                                GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
    if (!gs) return 4;

    PFNEGLGETPLATFORMDISPLAYEXTPROC get_plat =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    PFNEGLCREATEIMAGEKHRPROC create_img =
        (PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
    PFNEGLDESTROYIMAGEKHRPROC destroy_img =
        (PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC tex_img =
        (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    if (!get_plat || !create_img || !destroy_img || !tex_img) return 5;

    EGLDisplay dpy = get_plat(EGL_PLATFORM_GBM_KHR, gbm, NULL);
    EGLint maj = 0, min = 0, nc = 0; EGLConfig cfg = NULL;
    if (!eglInitialize(dpy, &maj, &min)) return 6;
    const char *exts = eglQueryString(dpy, EGL_EXTENSIONS);
    if (!exts || !strstr(exts, "EGL_EXT_image_dma_buf_import")) return 7;
    eglChooseConfig(dpy, NULL, &cfg, 1, &nc);
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, NULL);
    EGLSurface surf = eglCreateWindowSurface(dpy, cfg, (EGLNativeWindowType)(uintptr_t)gs, NULL);
    if (!eglMakeCurrent(dpy, surf, surf, ctx)) return 8;

    static const char *VS = "attribute vec3 a_pos; attribute vec2 a_uv; varying vec2 v_uv;"
                            "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 1.0); }";
    static const char *FS_COL = "varying vec2 v_uv; uniform vec4 u_col;"
                                "void main() { gl_FragColor = vec4(u_col.r, v_uv.x, v_uv.y, 1.0); }";
    static const char *FS_TEX = "varying vec2 v_uv; uniform sampler2D u_tex;"
                                "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";
    GLuint p_col = _build_prog(VS, FS_COL), p_tex = _build_prog(VS, FS_TEX);
    GLint u_col = glGetUniformLocation(p_col, "u_col");
    float quad[6 * 5] = {
        -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,  0.8f, -0.8f, 0.0f, 1.0f, 0.0f,  0.8f, 0.8f, 0.0f, 1.0f, 1.0f,
        -0.8f, -0.8f, 0.0f, 0.0f, 0.0f,  0.8f,  0.8f, 0.0f, 1.0f, 1.0f, -0.8f, 0.8f, 0.0f, 0.0f, 1.0f,
    };
    GLuint vbo = 0; glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (const void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (const void *)12);
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);

    /* 1. Initial Atomic KMS Modeset + VSync Atomic Flip on GF108M /dev/dri/card0 */
    uint32_t mode_blob = 0;
    drmModeCreatePropertyBlob(fd, &mode, sizeof(mode), &mode_blob);
    glUseProgram(p_col);
    glClearColor(0.05f, 0.08f, 0.14f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUniform4f(u_col, 0.3f, 0.5f, 0.8f, 1.0f); glDrawArrays(GL_TRIANGLES, 0, 6);
    if (!eglSwapBuffers(dpy, surf)) return 9;
    struct gbm_bo *bo0 = gbm_surface_lock_front_buffer(gs);
    uint32_t fb0 = _bo_fb(fd, bo0);
    if (!fb0) return 11;
    drmModeAtomicReqPtr req = drmModeAtomicAlloc();
    drmModeAtomicAddProperty(req, conn_id, _prop(fd, conn_id, DRM_MODE_OBJECT_CONNECTOR, "CRTC_ID"), crtc_id);
    drmModeAtomicAddProperty(req, crtc_id, _prop(fd, crtc_id, DRM_MODE_OBJECT_CRTC, "ACTIVE"), 1);
    drmModeAtomicAddProperty(req, crtc_id, _prop(fd, crtc_id, DRM_MODE_OBJECT_CRTC, "MODE_ID"), mode_blob);
    drmModeAtomicAddProperty(req, plane_id, _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_ID"), crtc_id);
    drmModeAtomicAddProperty(req, plane_id, _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_W"), (uint64_t)w << 16);
    drmModeAtomicAddProperty(req, plane_id, _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_H"), (uint64_t)h << 16);
    drmModeAtomicAddProperty(req, plane_id, _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_W"), w);
    drmModeAtomicAddProperty(req, plane_id, _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_H"), h);
    uint32_t p_fb = _prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "FB_ID");
    drmModeAtomicAddProperty(req, plane_id, p_fb, fb0);
    if (drmModeAtomicCommit(fd, req, DRM_MODE_ATOMIC_ALLOW_MODESET, NULL) != 0) return 12;
    drmModeAtomicFree(req);
    gbm_surface_release_buffer(gs, bo0);

    /* 2. Benchmark 30 unthrottled GF108M GPU + GBM zero-copy frames + final Atomic KMS flip */
    struct gbm_bo *last_bo = NULL; uint32_t last_fb = 0;
    const int NFRAMES = 30;
    double t0 = _now_s();
    for (int f = 0; f < NFRAMES; f++) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniform4f(u_col, 0.2f + 0.6f * ((float)f / (float)NFRAMES), 0.5f, 0.8f, 1.0f);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        if (!eglSwapBuffers(dpy, surf)) return 9;
        struct gbm_bo *bo = gbm_surface_lock_front_buffer(gs);
        uint32_t fb_id = _bo_fb(fd, bo);
        if (!fb_id) return 11;
        if (last_bo) gbm_surface_release_buffer(gs, last_bo);
        last_bo = bo; last_fb = fb_id;
    }
    double fps = (double)NFRAMES / (_now_s() - t0);
    req = drmModeAtomicAlloc();
    drmModeAtomicAddProperty(req, plane_id, p_fb, last_fb);
    if (drmModeAtomicCommit(fd, req, 0, NULL) != 0) return 12;
    drmModeAtomicFree(req);

    /* 3. Zero-copy DMA-BUF -> EGLImageKHR -> GL_TEXTURE_2D -> sample on GF108M! */
    int dmabuf_fd = gbm_bo_get_fd(last_bo);
    uint32_t dmabuf_stride = gbm_bo_get_stride(last_bo);
    if (dmabuf_fd < 0) return 13;
    EGLint iattrs[] = {
        EGL_WIDTH, (EGLint)w, EGL_HEIGHT, (EGLint)h,
        EGL_LINUX_DRM_FOURCC_EXT, (EGLint)DRM_FORMAT_XRGB8888,
        EGL_DMA_BUF_PLANE0_FD_EXT, dmabuf_fd,
        EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
        EGL_DMA_BUF_PLANE0_PITCH_EXT, (EGLint)dmabuf_stride, EGL_NONE
    };
    EGLImageKHR img = create_img(dpy, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, iattrs);
    if (img == EGL_NO_IMAGE_KHR) return 14;
    GLuint tex = 0; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    tex_img(GL_TEXTURE_2D, img);
    glUseProgram(p_tex);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    uint8_t px[4] = { 0 };
    glReadPixels((GLint)(w / 2), (GLint)(h / 2), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    if (px[0] < 140 || px[1] < 90 || px[2] < 90) return 15;
    printf("K2_GBM_OK backend=%s res=%ux%u frames=%d fps=%.1f kms_flips=2 dmabuf_fd=%d eglimg_center=(%u,%u,%u,%u)\n",
           gbm_device_get_backend_name(gbm), w, h, NFRAMES, fps, dmabuf_fd, px[0], px[1], px[2], px[3]);

    destroy_img(dpy, img); close(dmabuf_fd);
    if (last_bo) gbm_surface_release_buffer(gs, last_bo);
    drmModeDestroyPropertyBlob(fd, mode_blob);
    eglDestroySurface(dpy, surf); eglDestroyContext(dpy, ctx); eglTerminate(dpy);
    gbm_surface_destroy(gs); gbm_device_destroy(gbm);
    drmModeFreePlaneResources(pres); drmModeFreeConnector(conn); drmModeFreeResources(res);
    close(fd);
    return 0;
}

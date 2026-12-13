/* k7_video_tex3d.c - Live ffmpeg -> VA-API -> dma-buf -> EGLImage -> 3D Video-as-Texture (0 libfermi!) */
#define _POSIX_C_SOURCE 200809L
#include "va_fermi_abi.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include <dlfcn.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *VS_VT =
    "#version 300 es\n"
    "layout(location=0) in vec4 a_pos;\n"
    "layout(location=1) in vec2 a_uv;\n"
    "out vec2 v_uv;\n"
    "void main() { v_uv = a_uv; gl_Position = a_pos; }\n";

static const char *FS_VT =
    "#version 300 es\n"
    "precision mediump float;\n"
    "in vec2 v_uv;\n"
    "uniform sampler2D u_vid;\n"
    "out vec4 FragColor;\n"
    "void main() { vec4 c = texture(u_vid, v_uv); FragColor = vec4(c.zyx, 1.0); }\n";

int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const uint32_t VW = 640, VH = 360, W = 512, H = 512;
    size_t nv_sz = (size_t)VW * VH * 3U / 2U;
    uint8_t *nv12 = (uint8_t *)malloc(nv_sz);
    FILE *fi = fopen(argv[2], "rb");
    if (!fi || fread(nv12, 1, nv_sz, fi) != nv_sz) { fprintf(stderr, "[FAIL] read nv12\n"); return 1; }
    fclose(fi);

    /* 1. Decode/Convert ffmpeg NV12 -> XRGB8888 on GF108M via system libva.so.2 -> export dma-buf fd! */
    void *lv = dlopen("libva.so.2", RTLD_NOW | RTLD_GLOBAL), *lvd = dlopen("libva-drm.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!lv || !lvd) return 2;
    void *(*getDpy)(int) = dlsym(lvd, "vaGetDisplayDRM");
    VAStatus (*initVA)(void *, int *, int *) = dlsym(lv, "vaInitialize");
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

    int drm_fd = open(argv[1], O_RDWR | O_CLOEXEC);
    void *vadpy = getDpy(drm_fd); int vmaj = 0, vmin = 0;
    if (!vadpy || initVA(vadpy, &vmaj, &vmin) != VA_STATUS_SUCCESS) return 2;
    VAConfigID cfg = 0; VAContextID vctx = 0; mkCfg(vadpy, VAProfileNone, VAEntrypointVideoProc, NULL, 0, &cfg);
    VASurfaceID s_nv = 0, s_rgb = 0;
    mkS(vadpy, VA_RT_FORMAT_YUV420, VW, VH, &s_nv, 1, NULL, 0);
    mkS(vadpy, VA_RT_FORMAT_RGB32,  VW, VH, &s_rgb, 1, NULL, 0);
    mkCtx(vadpy, cfg, (int)VW, (int)VH, 0, &s_rgb, 1, &vctx);
    VAImage im; der(vadpy, s_nv, &im); void *p = NULL; map(vadpy, im.buf, &p);
    memcpy(p, nv12, nv_sz); unm(vadpy, im.buf); rmI(vadpy, im.image_id);
    VAProcPipelineParameterBuffer pp = { .surface = s_nv, .filter_flags = 0U };
    VABufferID pb = 0; mkB(vadpy, vctx, VAProcPipelineParameterBufferType, sizeof(pp), 1, &pp, &pb);
    beg(vadpy, vctx, s_rgb); ren(vadpy, vctx, &pb, 1); end(vadpy, vctx);
    VADRMPRIMESurfaceDescriptor prime; memset(&prime, 0, sizeof(prime));
    if (expS(vadpy, s_rgb, 0x40000000U, 1U, &prime) != VA_STATUS_SUCCESS || prime.objects[0].fd < 0) return 3;
    int dmabuf_fd = prime.objects[0].fd;

    /* 2. Zero-copy import dma-buf into EGLImage -> OpenGL ES 3.0 3D Quad on GF108M! */
    EGLDisplay edpy = eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint emaj = 0, emin = 0, ncfg = 0;
    eglInitialize(edpy, &emaj, &emin);
    static const EGLint ca[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE };
    static const EGLint pa[] = { EGL_WIDTH, 512, EGL_HEIGHT, 512, EGL_NONE };
    static const EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLConfig ecfg; eglChooseConfig(edpy, ca, &ecfg, 1, &ncfg);
    EGLSurface esurf = eglCreatePbufferSurface(edpy, ecfg, pa);
    EGLContext ectx = eglCreateContext(edpy, ecfg, EGL_NO_CONTEXT, xa);
    eglMakeCurrent(edpy, esurf, esurf, ectx);

    PFNEGLCREATEIMAGEKHRPROC pCreateImg = (PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
    PFNEGLDESTROYIMAGEKHRPROC pDestroyImg = (PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC pBindImg = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    EGLint iatt[] = { EGL_WIDTH, (EGLint)VW, EGL_HEIGHT, (EGLint)VH, EGL_LINUX_DRM_FOURCC_EXT, (EGLint)prime.fourcc,
                      EGL_DMA_BUF_PLANE0_FD_EXT, dmabuf_fd, EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
                      EGL_DMA_BUF_PLANE0_PITCH_EXT, (EGLint)prime.layers[0].pitch[0], EGL_NONE };
    EGLImageKHR eimg = pCreateImg(edpy, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, iatt);
    GLuint tex = 0; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); pBindImg(GL_TEXTURE_2D, eimg);

    GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER), pr = glCreateProgram();
    glShaderSource(vs, 1, &VS_VT, NULL); glCompileShader(vs);
    glShaderSource(fs, 1, &FS_VT, NULL); glCompileShader(fs);
    glAttachShader(pr, vs); glAttachShader(pr, fs); glLinkProgram(pr);
    static const float Q[6 * 6] = {
        -0.88f,-0.80f,0,1, 0,1,  0.88f,-0.80f,0,1, 1,1,  0.88f, 0.80f,0,1, 1,0,
        -0.88f,-0.80f,0,1, 0,1,  0.88f, 0.80f,0,1, 1,0, -0.88f, 0.80f,0,1, 0,0
    };
    GLuint vbo = 0; glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Q), Q, GL_STATIC_DRAW);
    glClearColor(0.05f, 0.08f, 0.14f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(pr); glUniform1i(glGetUniformLocation(pr, "u_vid"), 0);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 24, (void *)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 24, (void *)16);
    glDrawArrays(GL_TRIANGLES, 0, 6); glFinish();

    uint8_t *rgba = (uint8_t *)malloc(W * H * 4U);
    glReadPixels(0, 0, (GLsizei)W, (GLsizei)H, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    FILE *fo = fopen(argv[3], "wb"); if (fo) { fwrite(rgba, 1, W * H * 4U, fo); fclose(fo); }
    uint8_t *c = rgba + (256 * W + 256) * 4U;
    printf("K7_VIDTEX_OK dmabuf_fd=%d va=%d.%d egl_img=%d center=(%u,%u,%u,%u)\n",
           dmabuf_fd, vmaj, vmin, eimg != EGL_NO_IMAGE_KHR, c[0], c[1], c[2], c[3]);
    free(rgba); pDestroyImg(edpy, eimg); eglDestroyContext(edpy, ectx); eglDestroySurface(edpy, esurf); eglTerminate(edpy);
    close(dmabuf_fd); termVA(vadpy); close(drm_fd); free(nv12); dlclose(lvd); dlclose(lv);
    return (eimg != EGL_NO_IMAGE_KHR) ? 0 : 1;
}

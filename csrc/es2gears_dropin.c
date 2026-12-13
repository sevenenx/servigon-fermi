/* es2gears_dropin.c - Unmodified Standard OpenGL ES 2.0 Gears + FBO Demo (0 fermi.h!) */
#define _POSIX_C_SOURCE 200809L
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <X11/Xlib.h>
#include "es2gears_mesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static const char *GEAR_VS =
    "attribute vec3 a_pos;\n"
    "attribute vec3 a_nrm;\n"
    "uniform mat4 u_mvp;\n"
    "uniform mat4 u_model;\n"
    "varying vec3 v_nrm;\n"
    "void main() {\n"
    "    v_nrm = normalize((u_model * vec4(a_nrm, 0.0)).xyz);\n"
    "    gl_Position = u_mvp * vec4(a_pos, 1.0);\n"
    "}\n";

static const char *GEAR_FS =
    "precision mediump float;\n"
    "varying vec3 v_nrm;\n"
    "uniform vec3 u_color;\n"
    "uniform vec3 u_light;\n"
    "void main() {\n"
    "    vec3 N = normalize(v_nrm);\n"
    "    vec3 L = normalize(u_light);\n"
    "    float d = max(dot(N, L), 0.0);\n"
    "    vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));\n"
    "    float s = pow(max(dot(N, H), 0.0), 24.0) * 0.45;\n"
    "    vec3 col = u_color * (0.22 + 0.78 * d) + vec3(s, s, s);\n"
    "    gl_FragColor = vec4(col, 1.0);\n"
    "}\n";

static const char *FBO_VS =
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "varying vec2 v_uv;\n"
    "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }\n";

static const char *FBO_GEN_FS =
    "precision mediump float;\n"
    "varying vec2 v_uv;\n"
    "uniform float u_phase;\n"
    "void main() {\n"
    "    float r = 0.5 + 0.5 * sin(v_uv.x * 12.56 + u_phase);\n"
    "    float g = 0.5 + 0.5 * cos(v_uv.y * 12.56 - u_phase);\n"
    "    float b = 0.5 + 0.5 * sin((v_uv.x + v_uv.y) * 9.0);\n"
    "    gl_FragColor = vec4(r, g, b, 1.0);\n"
    "}\n";

static const char *QUAD_FS =
    "precision mediump float;\n"
    "varying vec2 v_uv;\n"
    "uniform sampler2D u_tex;\n"
    "void main() { gl_FragColor = texture2D(u_tex, v_uv); }\n";

static GLuint _mk_prog(const char *vs, const char *fs) {
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    glShaderSource(v, 1, &vs, NULL); glCompileShader(v);
    glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "GLSL link failed\n"); exit(3); }
    return p;
}

int main(int argc, char **argv) {
    const int W = 640, H = 480, nframes = (argc > 2) ? atoi(argv[2]) : 24;
    Display *xdpy = XOpenDisplay(NULL);
    if (!xdpy) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }
    Window xwin = XCreateSimpleWindow(xdpy, DefaultRootWindow(xdpy), 40, 40, W, H, 0, 0, 0);
    XStoreName(xdpy, xwin, "Fermi-Servigon Drop-in OpenGL ES 2.0 Gears + FBO");
    XMapWindow(xdpy, xwin); XSync(xdpy, False);

    EGLDisplay edpy = eglGetDisplay((EGLNativeDisplayType)xdpy);
    EGLint maj = 0, min = 0, ncfg = 0; EGLConfig cfg = NULL;
    eglInitialize(edpy, &maj, &min); eglBindAPI(EGL_OPENGL_ES_API);
    eglChooseConfig(edpy, NULL, &cfg, 1, &ncfg);
    EGLSurface surf = eglCreateWindowSurface(edpy, cfg, (EGLNativeWindowType)xwin, NULL);
    EGLContext ctx = eglCreateContext(edpy, cfg, EGL_NO_CONTEXT, NULL);
    eglMakeCurrent(edpy, surf, surf, ctx);
    printf("ES2_DROPIN_DEV=%s | %s | EGL %d.%d\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), maj, min);

    GLuint p_gear = _mk_prog(GEAR_VS, GEAR_FS);
    GLuint p_fbogen = _mk_prog(FBO_VS, FBO_GEN_FS);
    GLuint p_quad = _mk_prog(FBO_VS, QUAD_FS);

    /* 1. Create 256x256 FBO + Color Texture and render live procedural plasma on GF108M */
    GLuint fbo = 0, fbo_tex = 0;
    glGenTextures(1, &fbo_tex); glBindTexture(GL_TEXTURE_2D, fbo_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo_tex, 0);

    float full_q[6 * 4] = { -1,-1,0,0, 1,-1,1,0, 1,1,1,1, -1,-1,0,0, 1,1,1,1, -1,1,0,1 };
    float pip_q[6 * 4]  = { 0.56f,0.52f,0,0, 0.96f,0.52f,1,0, 0.96f,0.94f,1,1,
                            0.56f,0.52f,0,0, 0.96f,0.94f,1,1, 0.56f,0.94f,0,1 };
    GLuint qvb[2]; glGenBuffers(2, qvb);
    glBindBuffer(GL_ARRAY_BUFFER, qvb[0]); glBufferData(GL_ARRAY_BUFFER, sizeof(full_q), full_q, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, qvb[1]); glBufferData(GL_ARRAY_BUFFER, sizeof(pip_q), pip_q, GL_STATIC_DRAW);

    glUseProgram(p_fbogen);
    glUniform1f(glGetUniformLocation(p_fbogen, "u_phase"), 0.8f);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glBindBuffer(GL_ARRAY_BUFFER, qvb[0]);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void *)8);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    uint8_t fbo_px[4] = { 0 }; glReadPixels(128, 128, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, fbo_px);
    printf("ES2_FBO_RTT_PX=(%u,%u,%u)\n", fbo_px[0], fbo_px[1], fbo_px[2]);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    /* 2. Build 3 classic 3D gears (red 20T, green 10T, blue 10T) */
    gear_mesh_t gm[3];
    es2_build_gear(&gm[0], 1.0f, 4.0f, 4.7f, 1.0f, 20);
    es2_build_gear(&gm[1], 0.5f, 2.0f, 2.7f, 2.0f, 10);
    es2_build_gear(&gm[2], 1.3f, 2.0f, 2.7f, 0.5f, 10);
    GLuint gvb[3]; glGenBuffers(3, gvb);
    for (int i = 0; i < 3; i++) {
        glBindBuffer(GL_ARRAY_BUFFER, gvb[i]);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)gm[i].n * sizeof(gear_vtx_t)), gm[i].v, GL_STATIC_DRAW);
    }

    float proj[16]; float ar = (float)W / (float)H;
    cm_frustum(proj, -ar, ar, -1.0f, 1.0f, 5.0f, 60.0f);
    GLint loc_mvp = glGetUniformLocation(p_gear, "u_mvp"), loc_mod = glGetUniformLocation(p_gear, "u_model");
    GLint loc_col = glGetUniformLocation(p_gear, "u_color"), loc_lit = glGetUniformLocation(p_gear, "u_light");
    const float gcol[3][3] = { {0.90f,0.16f,0.12f}, {0.14f,0.84f,0.28f}, {0.20f,0.45f,0.95f} };
    const float gpos[3][2] = { {-3.0f,-2.0f}, {3.1f,-2.0f}, {-3.1f,4.2f} };

    struct timespec t0, t1; clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int f = 0; f < nframes; f++) {
        float ang = 12.0f + (float)f * 6.0f;
        glClearColor(0.05f, 0.08f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
        glUseProgram(p_gear); glUniform3f(loc_lit, 0.35f, 0.45f, 0.82f);

        float view[16]; cm_ident(view); cm_trans(view, 0.0f, 0.0f, -38.0f);
        cm_rot(view, 22.0f, 1, 0, 0); cm_rot(view, 28.0f, 0, 1, 0);
        for (int g = 0; g < 3; g++) {
            float mod[16], mv[16], mvp[16];
            cm_ident(mod); cm_trans(mod, gpos[g][0], gpos[g][1], 0.0f);
            float ga = (g == 0) ? ang : ((g == 1) ? (-2.0f * ang - 9.0f) : (-2.0f * ang - 25.0f));
            cm_rot(mod, ga, 0, 0, 1);
            cm_mul(mv, view, mod); cm_mul(mvp, proj, mv);
            glUniformMatrix4fv(loc_mvp, 1, GL_FALSE, mvp);
            glUniformMatrix4fv(loc_mod, 1, GL_FALSE, mod);
            glUniform3f(loc_col, gcol[g][0], gcol[g][1], gcol[g][2]);
            glBindBuffer(GL_ARRAY_BUFFER, gvb[g]);
            glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void *)0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void *)12);
            glDrawArrays(GL_TRIANGLES, 0, gm[g].n);
        }
        /* Draw live FBO-rendered texture in upper-right PIP window */
        glDisable(GL_DEPTH_TEST); glUseProgram(p_quad); glBindTexture(GL_TEXTURE_2D, fbo_tex);
        glUniform1i(glGetUniformLocation(p_quad, "u_tex"), 0);
        glBindBuffer(GL_ARRAY_BUFFER, qvb[1]);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (void *)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void *)8);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        eglSwapBuffers(edpy, surf);
    }
    glFinish(); clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) * 1e-6;
    printf("ES2_DROPIN_OK frames=%d total_ms=%.2f fps=%.1f\n", nframes, ms, (double)nframes * 1e3 / ms);

    if (argc > 1) {
        uint8_t *fb = (uint8_t *)malloc((size_t)W * H * 4U);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, fb);
        FILE *fo = fopen(argv[1], "wb"); if (fo) { fwrite(fb, 1, (size_t)W * H * 4U, fo); fclose(fo); }
        free(fb);
    }
    for (int i = 0; i < 3; i++) free(gm[i].v);
    eglDestroyContext(edpy, ctx); eglDestroySurface(edpy, surf); eglTerminate(edpy);
    XDestroyWindow(xdpy, xwin); XCloseDisplay(xdpy);
    return 0;
}

/* k4_gles3_probe.c - Unmodified WebGL 2 / OpenGL ES 3.0 (#version 300 es) Probe (0 libfermi!) */
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char *ES3_VS =
    "#version 300 es\n"
    "layout(location = 0) in vec4 a_pos;\n"
    "out vec4 v_col;\n"
    "void main() {\n"
    "    v_col = vec4(0.25, 0.78, 0.45, 1.0);\n"
    "    gl_Position = a_pos;\n"
    "}\n";

static const char *ES3_FS =
    "#version 300 es\n"
    "precision mediump float;\n"
    "in vec4 v_col;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    FragColor = v_col;\n"
    "}\n";

int main(void) {
    EGLDisplay dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint maj = 0, min = 0, ncfg = 0;
    if (!eglInitialize(dpy, &maj, &min)) { fprintf(stderr, "[FAIL] eglInitialize\n"); return 1; }
    static const EGLint ca[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE };
    static const EGLint pa[] = { EGL_WIDTH, 128, EGL_HEIGHT, 128, EGL_NONE };
    static const EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLConfig cfg; eglChooseConfig(dpy, ca, &cfg, 1, &ncfg);
    EGLSurface surf = eglCreatePbufferSurface(dpy, cfg, pa);
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, xa);
    if (!eglMakeCurrent(dpy, surf, surf, ctx)) { fprintf(stderr, "[FAIL] eglMakeCurrent\n"); return 1; }
    const char *ver = (const char *)glGetString(GL_VERSION);
    const char *sl = (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION);
    GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER), pr = glCreateProgram();
    glShaderSource(vs, 1, &ES3_VS, NULL); glCompileShader(vs);
    glShaderSource(fs, 1, &ES3_FS, NULL); glCompileShader(fs);
    glAttachShader(pr, vs); glAttachShader(pr, fs); glLinkProgram(pr);
    GLint ok = 0; glGetProgramiv(pr, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "[FAIL] #version 300 es link\n"); return 1; }
    static const float tri[12] = { -1, -1, 0, 1, 1, -1, 0, 1, 0, 1, 0, 1 };
    GLuint vbo = 0; glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(tri), tri, GL_STATIC_DRAW);
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(pr); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, (void*)0);
    glDrawArrays(GL_TRIANGLES, 0, 3); glFinish();
    uint8_t px[4] = {0}; glReadPixels(64, 48, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    printf("K4_GLES3_OK ver=%s sl=%s px=(%u,%u,%u,%u) err=%u\n", ver, sl, px[0], px[1], px[2], px[3], glGetError());
    eglDestroyContext(dpy, ctx); eglDestroySurface(dpy, surf); eglTerminate(dpy);
    return (strstr(ver, "OpenGL ES 3.0") && strstr(sl, "3.00") && px[1] > 160 && px[0] < 90) ? 0 : 1;
}

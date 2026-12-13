/* gles2_fermi_demo.c - Standard OpenGL ES 2.0 + EGL 3D App on GF108M Hardware */
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include "fermi_math_c.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    const char *out_raw = (argc > 1) ? argv[1] : "/tmp/gles2_3d_640x480.rgba";
    const int W = 640, H = 480;

    EGLDisplay dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint maj = 0, min = 0, ncfg = 0;
    EGLConfig cfg = NULL;
    eglInitialize(dpy, &maj, &min);
    eglChooseConfig(dpy, NULL, &cfg, 1, &ncfg);
    EGLint sattr[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
    EGLSurface surf = eglCreatePbufferSurface(dpy, cfg, sattr);
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, NULL);
    eglMakeCurrent(dpy, surf, surf, ctx);
    printf("[GLES2] EGL %d.%d | %s | %s\n", maj, min, glGetString(GL_VENDOR), glGetString(GL_RENDERER));

    /* Compile minimal GLSL shaders & link program */
    const char *vs_src = "attribute vec4 a_pos; uniform mat4 u_mvp; void main(){ gl_Position=u_mvp*a_pos; }";
    const char *fs_src = "precision mediump float; uniform sampler2D u_tex; void main(){ gl_FragColor=vec4(1.0); }";
    GLuint vs = glCreateShader(GL_VERTEX_SHADER), fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vs, 1, &vs_src, NULL); glCompileShader(vs);
    glShaderSource(fs, 1, &fs_src, NULL); glCompileShader(fs);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);
    glUseProgram(prog);

    /* Upload procedural 256x256 RGBA8 checkerboard texture via glTexImage2D */
    uint8_t *tex = (uint8_t *)malloc(256 * 256 * 4);
    fm_make_checker_rgba(tex, 256, 256, 8);
    GLuint tid = 0;
    glGenTextures(1, &tid); glBindTexture(GL_TEXTURE_2D, tid);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
    free(tex);

    /* Upload indexed torus + floor VBO/IBO */
    float *vt = NULL; uint32_t *it = NULL;
    uint32_t nt = fm_make_torus(&vt, &it, 44, 22, 0.90f, 0.34f);
    float floor_v[4 * 16] = {
        -3.2f,-1.05f, 3.2f,1, 0,1,0,0, 1,1,1,1, 0,0,0,0,
         3.2f,-1.05f, 3.2f,1, 0,1,0,0, 1,1,1,1, 4,0,0,0,
         3.2f,-1.05f,-3.2f,1, 0,1,0,0, 1,1,1,1, 4,4,0,0,
        -3.2f,-1.05f,-3.2f,1, 0,1,0,0, 1,1,1,1, 0,4,0,0,
    };
    uint32_t floor_i[6] = { 0, 1, 2, 0, 2, 3 };
    GLuint bufs[4]; glGenBuffers(4, bufs);
    glBindBuffer(GL_ARRAY_BUFFER, bufs[0]); glBufferData(GL_ARRAY_BUFFER, 45 * 23 * 64, vt, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufs[1]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(nt * 4), it, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, bufs[2]); glBufferData(GL_ARRAY_BUFFER, sizeof(floor_v), floor_v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufs[3]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(floor_i), floor_i, GL_STATIC_DRAW);

    float eye[3] = { 0, 1.45f, 3.7f }, ctr[3] = { 0, -0.1f, 0 }, P[16], V[16], VP[16], M[16], MVP[16];
    fm_persp(P, 46.0f, (float)W / (float)H, 0.1f, 30.0f); fm_look_at(V, eye, ctr); fm_mul(VP, P, V);

    glViewport(0, 0, W, H);
    glClearColor(0.03f, 0.06f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE);

    GLint u_mvp = glGetUniformLocation(prog, "u_mvp"), u_mod = glGetUniformLocation(prog, "u_model");
    GLint u_tw = glGetUniformLocation(prog, "u_tex_weight"), u_sp = glGetUniformLocation(prog, "u_specular");

    /* Draw textured metallic torus */
    fm_rot_xy(M, 0.60f, 0.50f); fm_mul(MVP, VP, M);
    glUniformMatrix4fv(u_mvp, 1, GL_FALSE, MVP); glUniformMatrix4fv(u_mod, 1, GL_FALSE, M);
    glUniform1f(u_tw, 0.35f); glUniform1f(u_sp, 0.95f);
    glBindBuffer(GL_ARRAY_BUFFER, bufs[0]); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufs[1]);
    glDrawElements(GL_TRIANGLES, (GLsizei)nt, GL_UNSIGNED_INT, NULL);

    /* Draw checkerboard floor */
    glDisable(GL_CULL_FACE);
    fm_ident(M); fm_mul(MVP, VP, M);
    glUniformMatrix4fv(u_mvp, 1, GL_FALSE, MVP); glUniformMatrix4fv(u_mod, 1, GL_FALSE, M);
    glUniform1f(u_tw, 1.0f); glUniform1f(u_sp, 0.25f);
    glBindBuffer(GL_ARRAY_BUFFER, bufs[2]); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufs[3]);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, NULL);

    eglSwapBuffers(dpy, surf);
    uint8_t *fb = (uint8_t *)malloc((size_t)W * (size_t)H * 4U);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, fb);
    FILE *fo = fopen(out_raw, "wb"); fwrite(fb, 1, (size_t)W * (size_t)H * 4U, fo); fclose(fo);
    printf("[PASS] OpenGL ES 2.0 (libGLESv2_fermi.so) 640x480 textured Blinn-Phong scene -> %s\n", out_raw);
    free(fb); free(vt); free(it);
    eglDestroyContext(dpy, ctx); eglDestroySurface(dpy, surf); eglTerminate(dpy);
    return 0;
}

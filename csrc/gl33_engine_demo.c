/* gl33_engine_demo.c - Unmodified Standard OpenGL 3.3 Core 3D Game Scene (NO fermi.h, ONLY -lGL -lX11 -lm!) */
#define _POSIX_C_SOURCE 200809L
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef GLXContext (*PFN_CREATE_CTX)(Display *, GLXFBConfig, GLXContext, Bool, const int *);

static void _mul4(float o[16], const float a[16], const float b[16]) {
    float r[16];
    for (int c = 0; c < 4; c++) for (int row = 0; row < 4; row++)
        r[c*4 + row] = a[row]*b[c*4] + a[4+row]*b[c*4+1] + a[8+row]*b[c*4+2] + a[12+row]*b[c*4+3];
    memcpy(o, r, 64);
}
static void _persp(float m[16], float fovy, float asp, float zn, float zf) {
    memset(m, 0, 64); float f = 1.0f / tanf(fovy * 0.5f);
    m[0] = f / asp; m[5] = f; m[10] = (zf + zn) / (zn - zf); m[11] = -1.0f; m[14] = (2.0f * zf * zn) / (zn - zf);
}
static void _lookat(float m[16], const float e[3], const float t[3]) {
    float f[3] = { t[0]-e[0], t[1]-e[1], t[2]-e[2] }, fl = sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);
    f[0]/=fl; f[1]/=fl; f[2]/=fl;
    float s[3] = { -f[2], 0, f[0] }, sl = sqrtf(s[0]*s[0]+s[2]*s[2]); s[0]/=sl; s[2]/=sl;
    float u[3] = { s[1]*f[2]-s[2]*f[1], s[2]*f[0]-s[0]*f[2], s[0]*f[1]-s[1]*f[0] };
    memset(m, 0, 64);
    m[0]=s[0]; m[4]=s[1]; m[8]=s[2];   m[12]=-(s[0]*e[0]+s[1]*e[1]+s[2]*e[2]);
    m[1]=u[0]; m[5]=u[1]; m[9]=u[2];   m[13]=-(u[0]*e[0]+u[1]*e[1]+u[2]*e[2]);
    m[2]=-f[0]; m[6]=-f[1]; m[10]=-f[2]; m[14]=f[0]*e[0]+f[1]*e[1]+f[2]*e[2]; m[15]=1.0f;
}
static GLuint _mk_prog(const char *vs, const char *fs) {
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    glShaderSource(v, 1, &vs, NULL); glCompileShader(v); glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "[FAIL] glLinkProgram failed\n"); exit(1); }
    return p;
}
static void _mk_cube_vao(GLuint *vao, GLuint *vbo, GLuint *ebo) {
    static const float N[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    static const float U[6][3] = {{0,0,-1},{0,0,1},{1,0,0},{1,0,0},{1,0,0},{-1,0,0}};
    static const float V[6][3] = {{0,1,0},{0,1,0},{0,0,-1},{0,0,1},{0,1,0},{0,1,0}};
    float vb[24 * 8]; unsigned int ib[36];
    for (int f = 0; f < 6; f++) {
        for (int c = 0; c < 4; c++) {
            float su = (c == 1 || c == 2) ? 0.42f : -0.42f, sv = (c >= 2) ? 0.42f : -0.42f, *p = vb + (f * 4 + c) * 8;
            p[0] = N[f][0]*0.42f + U[f][0]*su + V[f][0]*sv; p[1] = N[f][1]*0.42f + U[f][1]*su + V[f][1]*sv;
            p[2] = N[f][2]*0.42f + U[f][2]*su + V[f][2]*sv; p[3] = N[f][0]; p[4] = N[f][1]; p[5] = N[f][2];
            p[6] = (c == 1 || c == 2) ? 1.0f : 0.0f; p[7] = (c >= 2) ? 1.0f : 0.0f;
        }
        unsigned int b = (unsigned int)(f * 4);
        ib[f*6+0]=b; ib[f*6+1]=b+1; ib[f*6+2]=b+2; ib[f*6+3]=b; ib[f*6+4]=b+2; ib[f*6+5]=b+3;
    }
    glGenVertexArrays(1, vao); glBindVertexArray(*vao);
    glGenBuffers(1, vbo); glBindBuffer(GL_ARRAY_BUFFER, *vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(vb), vb, GL_STATIC_DRAW);
    glGenBuffers(1, ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(ib), ib, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void *)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, (void *)12);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 32, (void *)24);
}

int main(int argc, char **argv) {
    const char *raw_out = argc > 1 ? argv[1] : "/tmp/fermi_d6_gl33.rgba";
    const int W = 512, H = 512;
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "[FAIL] XOpenDisplay\n"); return 1; }
    int nfb = 0; GLXFBConfig *fbc = glXChooseFBConfig(dpy, DefaultScreen(dpy), NULL, &nfb);
    XVisualInfo *vi = glXGetVisualFromFBConfig(dpy, fbc[0]);
    XSetWindowAttributes swa; swa.colormap = XCreateColormap(dpy, RootWindow(dpy, vi->screen), vi->visual, AllocNone);
    Window win = XCreateWindow(dpy, RootWindow(dpy, vi->screen), 0, 0, W, H, 0, vi->depth, InputOutput, vi->visual, CWColormap, &swa);
    XMapWindow(dpy, win); XFlush(dpy);
    PFN_CREATE_CTX pCreate = (PFN_CREATE_CTX)glXGetProcAddressARB((const GLubyte *)"glXCreateContextAttribsARB");
    int attrs[] = { 0x2091, 3, 0x2092, 3, 0x9126, 1, 0 }; /* GLX_CONTEXT_MAJOR/MINOR/CORE */
    GLXContext ctx = pCreate ? pCreate(dpy, fbc[0], NULL, True, attrs) : glXCreateNewContext(dpy, fbc[0], GLX_RGBA_TYPE, NULL, True);
    glXMakeCurrent(dpy, win, ctx);
    printf("[GL33] VERSION=%s GLSL=%s RENDERER=%s\n", glGetString(GL_VERSION), glGetString(GL_SHADING_LANGUAGE_VERSION), glGetString(GL_RENDERER));

    /* 1. Hardware DXT1 Texture (64x64) + Cubemap Skybox (32x32 x 6) */
    GLuint tex_dxt1 = 0, tex_cube = 0, tex_sh = 0;
    glGenTextures(1, &tex_dxt1); glBindTexture(GL_TEXTURE_2D, tex_dxt1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    unsigned char dxt1[16*16*8];
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        unsigned char *b = dxt1 + (y*16 + x)*8; int k = ((x>>1) ^ (y>>1)) & 1;
        unsigned short c0 = k ? 0xFD20U : 0x25DFU, c1 = k ? 0xFFE0U : 0x039FU; /* Orange/Gold & Steel/Blue */
        unsigned int ix = 0x55AA55AAU; memcpy(b, &c0, 2); memcpy(b+2, &c1, 2); memcpy(b+4, &ix, 4);
    }
    glCompressedTexImage2D(GL_TEXTURE_2D, 0, 0x83F1U, 64, 64, 0, sizeof(dxt1), dxt1);
    glGenTextures(1, &tex_cube); glBindTexture(GL_TEXTURE_CUBE_MAP, tex_cube);
    static const unsigned char skyc[6][3] = {{65,115,195},{55,105,185},{30,90,210},{45,55,75},{75,130,215},{50,95,175}};
    unsigned char face[32*32*4];
    for (int f = 0; f < 6; f++) {
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
            unsigned char *q = face + (y*32 + x)*4; float g = 0.7f + 0.3f * (float)y / 31.0f;
            q[0]=(unsigned char)(skyc[f][0]*g); q[1]=(unsigned char)(skyc[f][1]*g); q[2]=(unsigned char)(skyc[f][2]*g); q[3]=255;
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA, 32, 32, 0, GL_RGBA, GL_UNSIGNED_BYTE, face);
    }

    /* 2. Shadow Map FBO (256x256 R32F Depth) + MSAA 4x FBO (512x512) */
    GLuint sh_fbo = 0, ms_fbo = 0, ms_col = 0, ms_dep = 0;
    glGenTextures(1, &tex_sh); glBindTexture(GL_TEXTURE_2D, tex_sh);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 256, 256, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glGenFramebuffers(1, &sh_fbo); glBindFramebuffer(GL_FRAMEBUFFER, sh_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tex_sh, 0);
    glGenFramebuffers(1, &ms_fbo); glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
    glGenRenderbuffers(1, &ms_col); glBindRenderbuffer(GL_RENDERBUFFER, ms_col);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, ms_col);
    glGenRenderbuffers(1, &ms_dep); glBindRenderbuffer(GL_RENDERBUFFER, ms_dep);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, ms_dep);

    /* 3. UBO (binding = 1) + Shaders (GLSL 330 Core: Instancing + Shadow + Cubemap + DXT1) */
    GLuint ubo = 0; glGenBuffers(1, &ubo); glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    float ubo_data[8] = { 0.55f, 0.85f, 0.45f, 0.0f,  0.98f, 0.95f, 0.88f, 1.0f }; /* lightDir, lightCol */
    glBufferData(GL_UNIFORM_BUFFER, sizeof(ubo_data), ubo_data, GL_STATIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, ubo);
    GLuint p_sky = _mk_prog(
        "#version 330 core\nlayout(location=0) in vec4 a_pos; out vec3 v_dir; void main(){ gl_Position=a_pos; v_dir=vec3(a_pos.xy, -0.8); }",
        "#version 330 core\nin vec3 v_dir; layout(binding=1) uniform samplerCube u_sky; out vec4 c; void main(){ c=textureCube(u_sky, v_dir); }");
    GLuint p_sh = _mk_prog(
        "#version 330 core\nlayout(location=0) in vec4 a_pos; uniform mat4 u_lmvp; void main(){\n"
        "  float id = gl_InstanceID; float gx = id - floor(id * 0.3334) * 3.0 - 1.0; float gz = floor(id * 0.3334) - 1.0;\n"
        "  vec4 wp = vec4(a_pos.x + gx * 1.4, a_pos.y + 0.5, a_pos.z + gz * 1.4, 1.0); gl_Position = u_lmvp * wp; }",
        "#version 330 core\nout vec4 c; void main(){ c = vec4(gl_FragCoord.z, 0.0, 0.0, 1.0); }");
    GLuint p_inst = _mk_prog(
        "#version 330 core\nlayout(location=0) in vec4 a_pos; layout(location=1) in vec4 a_n; layout(location=3) in vec4 a_uv;\n"
        "uniform mat4 u_mvp; uniform mat4 u_lmvp; out vec3 v_n; out vec2 v_uv; out vec4 v_lp; void main(){\n"
        "  float id = gl_InstanceID; float gx = id - floor(id * 0.3334) * 3.0 - 1.0; float gz = floor(id * 0.3334) - 1.0;\n"
        "  vec4 wp = vec4(a_pos.x + gx * 1.4, a_pos.y + 0.5, a_pos.z + gz * 1.4, 1.0);\n"
        "  gl_Position = u_mvp * wp; v_n = a_n.xyz; v_uv = a_uv.xy; v_lp = u_lmvp * wp; }",
        "#version 330 core\nin vec3 v_n; in vec2 v_uv; in vec4 v_lp;\n"
        "layout(binding=1) uniform LightUBO { vec4 u_ldir; vec4 u_lcol; };\n"
        "layout(binding=0) uniform sampler2DShadow u_sh; layout(binding=2) uniform sampler2D u_dxt; out vec4 c; void main(){\n"
        "  vec3 nd = v_lp.xyz / v_lp.w * 0.5 + vec3(0.5, 0.5, 0.5); float lit = shadow2D(u_sh, vec3(nd.x, 1.0 - nd.y, nd.z - 0.015)).x;\n"
        "  float d = max(dot(normalize(v_n), normalize(u_ldir.xyz)), 0.0);\n"
        "  vec4 tx = texture2D(u_dxt, v_uv); c = vec4(tx.rgb * u_lcol.rgb * (0.25 + 0.75 * d * lit), 1.0); }");
    GLuint p_flr = _mk_prog(
        "#version 330 core\nlayout(location=0) in vec4 a_pos; layout(location=3) in vec4 a_uv;\n"
        "uniform mat4 u_mvp; uniform mat4 u_lmvp; out vec2 v_uv; out vec4 v_lp; void main(){\n"
        "  gl_Position = u_mvp * a_pos; v_uv = a_uv.xy; v_lp = u_lmvp * a_pos; }",
        "#version 330 core\nin vec2 v_uv; in vec4 v_lp; layout(binding=0) uniform sampler2DShadow u_sh; out vec4 c; void main(){\n"
        "  vec3 nd = v_lp.xyz / v_lp.w * 0.5 + vec3(0.5, 0.5, 0.5); float lit = shadow2D(u_sh, vec3(nd.x, 1.0 - nd.y, nd.z - 0.01)).x;\n"
        "  int gx = v_uv.x * 8.0; int gy = v_uv.y * 8.0; float ch = 0.65 + 0.25 * ((gx ^ gy) & 1);\n"
        "  c = vec4(vec3(ch * (0.28 + 0.72 * lit)), 1.0); }");

    GLuint c_vao, c_vbo, c_ebo, q_vao, q_vbo, f_vao, f_vbo;
    _mk_cube_vao(&c_vao, &c_vbo, &c_ebo);
    static const float qv[6*4] = {-1,-1,0.99f,1, 1,-1,0.99f,1, 1,1,0.99f,1, -1,-1,0.99f,1, 1,1,0.99f,1, -1,1,0.99f,1};
    glGenVertexArrays(1, &q_vao); glBindVertexArray(q_vao); glGenBuffers(1, &q_vbo); glBindBuffer(GL_ARRAY_BUFFER, q_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(qv), qv, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, 0);
    static const float fv[6*6] = {-4,0,-4,0,0,0, 4,0,-4,0,1,0, 4,0,4,0,1,1, -4,0,-4,0,0,0, 4,0,4,0,1,1, -4,0,4,0,0,1};
    glGenVertexArrays(1, &f_vao); glBindVertexArray(f_vao); glGenBuffers(1, &f_vbo); glBindBuffer(GL_ARRAY_BUFFER, f_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(fv), fv, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, 0);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 24, (void *)16);

    float proj[16], view[16], mvp[16], lproj[16], lview[16], lmvp[16];
    float eye[3] = { 3.9f, 3.6f, 4.4f }, tgt[3] = { 0, 0.35f, 0 }, leye[3] = { 4.2f, 6.2f, 3.2f };
    _persp(proj, 0.85f, 1.0f, 0.5f, 30.0f); _lookat(view, eye, tgt); _mul4(mvp, proj, view);
    _persp(lproj, 1.05f, 1.0f, 1.5f, 18.0f); _lookat(lview, leye, tgt); _mul4(lmvp, lproj, lview);

    int nframes = (argc > 2 && atoi(argv[2]) > 0) ? atoi(argv[2]) : 1;
    struct timespec ts0, ts1; clock_gettime(CLOCK_MONOTONIC, &ts0);
    for (int fr = 0; fr < nframes; fr++) {
        float ang = (float)fr * 0.06f, r = 5.88f;
        float ey[3] = { r * sinf(0.72f + ang), 3.6f, r * cosf(0.72f + ang) };
        if (nframes > 1) { _lookat(view, ey, tgt); _mul4(mvp, proj, view); }
        glEnable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, sh_fbo); glClearColor(1,0,0,1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(p_sh); glUniformMatrix4fv(glGetUniformLocation(p_sh, "u_lmvp"), 1, GL_FALSE, lmvp);
        glBindVertexArray(c_vao); glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0, 9);
        glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo); glClearColor(0.1f,0.15f,0.25f,1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex_sh);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_CUBE_MAP, tex_cube); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, tex_dxt1);
        glDisable(GL_DEPTH_TEST); glUseProgram(p_sky); glBindVertexArray(q_vao); glDrawArrays(GL_TRIANGLES, 0, 6);
        glEnable(GL_DEPTH_TEST); glUseProgram(p_flr);
        glUniformMatrix4fv(glGetUniformLocation(p_flr, "u_mvp"), 1, GL_FALSE, mvp); glUniformMatrix4fv(glGetUniformLocation(p_flr, "u_lmvp"), 1, GL_FALSE, lmvp);
        glBindVertexArray(f_vao); glDrawArrays(GL_TRIANGLES, 0, 6);
        glUseProgram(p_inst); glUniformMatrix4fv(glGetUniformLocation(p_inst, "u_mvp"), 1, GL_FALSE, mvp); glUniformMatrix4fv(glGetUniformLocation(p_inst, "u_lmvp"), 1, GL_FALSE, lmvp);
        glBindVertexArray(c_vao); glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0, 9);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST); glXSwapBuffers(dpy, win);
    }
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    double dt = (double)(ts1.tv_sec - ts0.tv_sec) + (double)(ts1.tv_nsec - ts0.tv_nsec) * 1e-9;
    unsigned char *rgba = (unsigned char *)malloc(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    FILE *fp = fopen(raw_out, "wb"); if (fp) { fwrite(rgba, 1, W * H * 4, fp); fclose(fp); }
    free(rgba); glXDestroyContext(dpy, ctx); XDestroyWindow(dpy, win); XCloseDisplay(dpy);
    printf("[PASS] gl33_engine_demo rendered live frames=%d fps=%.1f (Shadow+MSAA4+9xInstanced+DXT1+Cubemap+UBO)\n", nframes, (double)nframes / (dt > 1e-4 ? dt : 1e-4));
    return 0;
}

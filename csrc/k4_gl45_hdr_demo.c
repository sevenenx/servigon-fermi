/* k4_gl45_hdr_demo.c - Unmodified OpenGL 4.5 Core HDR PBR + Compute + BC5 + ACES (0 libfermi!) */
#define _POSIX_C_SOURCE 200809L
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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
    m[0]=s[0]; m[4]=s[1]; m[8]=s[2]; m[12]=-(s[0]*e[0]+s[1]*e[1]+s[2]*e[2]);
    m[1]=u[0]; m[5]=u[1]; m[9]=u[2]; m[13]=-(u[0]*e[0]+u[1]*e[1]+u[2]*e[2]);
    m[2]=-f[0]; m[6]=-f[1]; m[10]=-f[2]; m[14]=f[0]*e[0]+f[1]*e[1]+f[2]*e[2]; m[15]=1.0f;
}
static GLuint _mk_prog(const char *vs, const char *fs) {
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    glShaderSource(v, 1, &vs, NULL); glCompileShader(v); glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "[FAIL] glLinkProgram\n"); exit(1); }
    return p;
}
static GLuint _mk_comp(const char *cs) {
    GLuint s = glCreateShader(GL_COMPUTE_SHADER), p = glCreateProgram();
    glShaderSource(s, 1, &cs, NULL); glCompileShader(s); glAttachShader(p, s); glLinkProgram(p);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { fprintf(stderr, "[FAIL] compute link\n"); exit(1); }
    return p;
}
static void _mk_sphere(GLuint *vao, GLuint *vbo, GLuint *ebo, GLsizei *nidx) {
    const int S = 20, R = 14; float vb[(R+1)*(S+1)*8]; unsigned int ib[R*S*6]; int vi = 0, ii = 0;
    for (int r = 0; r <= R; r++) {
        float phi = (float)r * 3.1415926f / (float)R;
        for (int s = 0; s <= S; s++) {
            float th = (float)s * 6.2831853f / (float)S;
            float nx = sinf(phi)*cosf(th), ny = cosf(phi), nz = sinf(phi)*sinf(th);
            vb[vi++]=nx*0.64f; vb[vi++]=ny*0.64f; vb[vi++]=nz*0.64f;
            vb[vi++]=nx; vb[vi++]=ny; vb[vi++]=nz; vb[vi++]=(float)s/S; vb[vi++]=(float)r/R;
        }
    }
    for (int r = 0; r < R; r++) for (int s = 0; s < S; s++) {
        unsigned a = (unsigned)(r*(S+1)+s), b = a + (unsigned)(S+1);
        ib[ii++]=a; ib[ii++]=b; ib[ii++]=a+1; ib[ii++]=b; ib[ii++]=b+1; ib[ii++]=a+1;
    }
    *nidx = ii; glGenVertexArrays(1, vao); glBindVertexArray(*vao);
    glGenBuffers(1, vbo); glBindBuffer(GL_ARRAY_BUFFER, *vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(vb), vb, GL_STATIC_DRAW);
    glGenBuffers(1, ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(ib), ib, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, (void*)24);
}
static const char *CS_PART =
    "#version 450\nlayout(local_size_x = 64) in;\n"
    "layout(std430, binding = 0) buffer Pos { vec4 pos[]; };\n"
    "layout(std430, binding = 1) buffer Vel { vec4 vel[]; };\n"
    "void main() { float i = gl_GlobalInvocationID.x; vec4 p = pos[i]; vec4 v = vel[i]; float dt = 0.25;\n"
    "    barrier(); pos[i] = vec4(p.x + v.x * dt, p.y + v.y * dt - 4.9 * dt * dt, p.z + v.z * dt, 1.0); }\n";
static const char *VS_PBR =
    "#version 450 core\n"
    "layout(location=0) in vec3 a_pos; layout(location=1) in vec3 a_nrm; layout(location=2) in vec2 a_uv;\n"
    "layout(std140, binding=1) uniform BoneUBO { vec4 u_bone; vec4 u_cam; };\n"
    "uniform mat4 u_mvp; uniform vec4 u_off; out vec3 v_nrm; out vec3 v_pos; out vec2 v_uv;\n"
    "void main() { vec3 wp = a_pos + u_off.xyz + u_bone.xyz;\n"
    "    v_pos = wp; v_nrm = a_nrm; v_uv = a_uv; gl_Position = u_mvp * vec4(wp, 1.0); }\n";
static const char *FS_PBR =
    "#version 450 core\nin vec3 v_nrm; in vec3 v_pos; in vec2 v_uv;\n"
    "uniform sampler2D u_norm; uniform vec4 u_albedo; uniform vec4 u_pbr; uniform vec4 u_light;\n"
    "out vec4 FragColor;\nvoid main() {\n"
    "    vec3 nm = texture(u_norm, v_uv * 3.0).xyz * 2.0 - vec3(1.0);\n"
    "    vec3 N = normalize(v_nrm + nm * 0.14); vec3 L = normalize(u_light.xyz);\n"
    "    vec3 V = normalize(vec3(0.0, 0.9, 3.6) - v_pos); vec3 H = normalize(L + V);\n"
    "    float ndl = max(dot(N, L), 0.0); float ndh = max(dot(N, H), 0.0);\n"
    "    float rough = max(u_pbr.x, 0.08); float a2 = rough * rough;\n"
    "    float d = ndh * ndh * (a2 - 1.0) + 1.0; float D = a2 / max(3.14159 * d * d, 0.002);\n"
    "    float F = u_pbr.y + (1.0 - u_pbr.y) * pow(1.0 - max(dot(H, V), 0.0), 4.0);\n"
    "    vec3 hdr = u_albedo.xyz * (0.18 + 0.85 * ndl) + vec3(1.0, 0.95, 0.88) * (D * F * ndl * 0.55);\n"
    "    FragColor = vec4(clamp(hdr, 0.0, 1.0), 1.0); }\n";
static const char *VS_QUAD =
    "#version 450 core\nlayout(location=0) in vec3 a_pos; layout(location=2) in vec2 a_uv; out vec2 v_uv;\n"
    "void main() { v_uv = a_uv; gl_Position = vec4(a_pos.xy, 0.0, 1.0); }\n";
static const char *FS_ACES =
    "#version 450 core\nin vec2 v_uv; uniform sampler2D u_hdr; out vec4 FragColor;\n"
    "void main() { vec3 x = texture(u_hdr, v_uv).xyz * 1.25;\n"
    "    vec3 y = (x * (2.51 * x + vec3(0.03))) / (x * (2.43 * x + vec3(0.59)) + vec3(0.14));\n"
    "    FragColor = vec4(pow(clamp(y, 0.0, 1.0), vec3(0.90)), 1.0); }\n";
static double _now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

int main(int argc, char **argv) {
    Display *dpy = XOpenDisplay(NULL); Window win = 0; GLXContext ctx = NULL;
    if (dpy) {
        int nfb = 0; GLXFBConfig *fb = glXChooseFBConfig(dpy, DefaultScreen(dpy), NULL, &nfb);
        XVisualInfo *vi = glXGetVisualFromFBConfig(dpy, fb[0]);
        XSetWindowAttributes swa; swa.colormap = XCreateColormap(dpy, RootWindow(dpy, vi->screen), vi->visual, AllocNone);
        win = XCreateWindow(dpy, RootWindow(dpy, vi->screen), 0, 0, 512, 512, 0, vi->depth, InputOutput, vi->visual, CWColormap, &swa);
        XMapWindow(dpy, win); XFlush(dpy);
        ctx = glXCreateNewContext(dpy, fb[0], GLX_RGBA_TYPE, NULL, True);
        glXMakeCurrent(dpy, win, ctx); XFree(vi); XFree(fb);
    } else { ctx = glXCreateContext(NULL, NULL, NULL, True); glXMakeCurrent(NULL, 0, ctx); }
    const char *ver = (const char *)glGetString(GL_VERSION), *glext = glXQueryExtensionsString(dpy, 0);
    GLint maj = 0, min = 0, next = 0; glGetIntegerv(GL_MAJOR_VERSION, &maj); glGetIntegerv(GL_MINOR_VERSION, &min); glGetIntegerv(GL_NUM_EXTENSIONS, &next);
    if (maj < 4 || min < 5 || next < 14 || !strstr(glext, "GLX_EXT_create_context_es2_profile")) return 1;
    GLuint ssbo[2]; glGenBuffers(2, ssbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo[0]);
    glBufferStorage(GL_SHADER_STORAGE_BUFFER, 64*16, NULL, GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT|GL_MAP_READ_BIT|GL_MAP_WRITE_BIT);
    float *pos = (float *)glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, 64*16, GL_MAP_READ_BIT|GL_MAP_WRITE_BIT|GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo[1]);
    glBufferStorage(GL_SHADER_STORAGE_BUFFER, 64*16, NULL, GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT|GL_MAP_WRITE_BIT);
    float *vel = (float *)glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, 64*16, GL_MAP_WRITE_BIT|GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT);
    for (int i = 0; i < 64; i++) { pos[i*4]=0; pos[i*4+1]=10.0f; pos[i*4+2]=0; pos[i*4+3]=1; vel[i*4]=1.0f; vel[i*4+1]=2.0f; vel[i*4+2]=0; vel[i*4+3]=0; }
    GLuint cprog = _mk_comp(CS_PART); glUseProgram(cprog);
    glBindBuffersBase(GL_SHADER_STORAGE_BUFFER, 0, 2, ssbo);
    glDispatchCompute(1, 1, 1); glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    float part_y = pos[1];
    uint8_t bc5[8*8*16]; memset(bc5, 0x80, sizeof(bc5));
    for (int i = 0; i < 64; i++) { bc5[i*16] = 175; bc5[i*16+1] = 95; bc5[i*16+8] = 185; bc5[i*16+9] = 85; }
    GLuint ntex = 0, hdr_tex = 0, hdr_fbo = 0; glGenTextures(1, &ntex); glBindTexture(GL_TEXTURE_2D, ntex);
    glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_COMPRESSED_RG_RGTC2, 32, 32, 0, sizeof(bc5), bc5); glGenerateMipmap(GL_TEXTURE_2D);
    glGenTextures(1, &hdr_tex); glBindTexture(GL_TEXTURE_2D, hdr_tex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA16F, 512, 512);
    glGenFramebuffers(1, &hdr_fbo); glBindFramebuffer(GL_FRAMEBUFFER, hdr_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdr_tex, 0);
    GLuint p_pbr = _mk_prog(VS_PBR, FS_PBR), p_aces = _mk_prog(VS_QUAD, FS_ACES), vao = 0, vbo = 0, ebo = 0, qvao = 0, qvbo = 0, ubo = 0, qid = 0;
    GLsizei nidx = 0; _mk_sphere(&vao, &vbo, &ebo, &nidx);
    static const float QV[6*8] = {-1,-1,0,0,0,1,0,0, 1,-1,0,0,0,1,1,0, 1,1,0,0,0,1,1,1, -1,-1,0,0,0,1,0,0, 1,1,0,0,0,1,1,1, -1,1,0,0,0,1,0,1};
    glGenVertexArrays(1, &qvao); glBindVertexArray(qvao); glGenBuffers(1, &qvbo); glBindBuffer(GL_ARRAY_BUFFER, qvbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(QV), QV, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, (void*)24);
    glGenBuffers(1, &ubo); glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferData(GL_UNIFORM_BUFFER, 32, NULL, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, ubo); glGenQueries(1, &qid);
    float proj[16], view[16], mvp[16], ubod[8] = {0, 0, 0, 1.0f, 0, 0.9f, 3.6f, 1.0f};
    const float eye[3] = {0, 0.9f, 3.4f}, tgt[3] = {0, 0, 0};
    _persp(proj, 0.85f, 1.0f, 0.1f, 30.0f); _lookat(view, eye, tgt); _mul4(mvp, proj, view);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, 32, ubod);
    double t0 = _now(); GLuint64 gpu_ns = 0;
    for (int f = 0; f < 60; f++) {
        glBindFramebuffer(GL_FRAMEBUFFER, hdr_fbo); glEnable(GL_DEPTH_TEST); glClearColor(0.05f, 0.08f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glBeginQuery(GL_TIME_ELAPSED, qid);
        glUseProgram(p_pbr); glBindVertexArray(vao); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, ntex);
        glUniform1i(glGetUniformLocation(p_pbr, "u_norm"), 0);
        glUniformMatrix4fv(glGetUniformLocation(p_pbr, "u_mvp"), 1, GL_FALSE, mvp);
        glUniform4f(glGetUniformLocation(p_pbr, "u_light"), 0.55f + 0.25f*cosf(f*0.08f), 0.82f, 0.72f, 0.0f);
        static const float cols[3][4]={{0.96f,0.72f,0.22f,1},{0.18f,0.70f,0.98f,1},{0.94f,0.26f,0.34f,1}};
        static const float offs[3][3]={{-1.08f,-0.04f,-0.1f},{0.0f,0.06f,0.25f},{1.08f,-0.04f,-0.1f}};
        for (int s = 0; s < 3; s++) {
            glUniform4f(glGetUniformLocation(p_pbr, "u_off"), offs[s][0], offs[s][1], offs[s][2], 0);
            glUniform4fv(glGetUniformLocation(p_pbr, "u_albedo"), 1, cols[s]);
            glUniform4f(glGetUniformLocation(p_pbr, "u_pbr"), 0.14f + s*0.20f, s==0?0.92f:0.40f, 0, 0);
            glDrawElements(GL_TRIANGLES, nidx, GL_UNSIGNED_INT, 0);
        }
        glEndQuery(GL_TIME_ELAPSED);
        glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_DEPTH_TEST); glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(p_aces); glBindVertexArray(qvao); glBindTexture(GL_TEXTURE_2D, hdr_tex);
        glUniform1i(glGetUniformLocation(p_aces, "u_hdr"), 0); glDrawArrays(GL_TRIANGLES, 0, 6);
        GLsync sy = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        glClientWaitSync(sy, GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000ULL); glDeleteSync(sy);
    }
    double fps = 60.0 / (_now() - t0); glGetQueryObjectui64v(qid, GL_QUERY_RESULT, &gpu_ns);
    uint8_t *img = (uint8_t *)malloc(512*512*4); glReadPixels(0, 0, 512, 512, GL_RGBA, GL_UNSIGNED_BYTE, img);
    if (argc > 1) { FILE *fp = fopen(argv[1], "wb"); if (fp) { fwrite(img, 1, 512*512*4, fp); fclose(fp); } }
    uint8_t *c = img + (256*512 + 256)*4;
    printf("K4_GL45_OK ver=%s maj=%d min=%d exts=%d fps=%.1f gpu_ns=%llu part_y=%.3f center=(%u,%u,%u,%u) err=%u\n",
           ver, maj, min, next, fps, (unsigned long long)gpu_ns, part_y, c[0], c[1], c[2], c[3], glGetError());
    free(img); glXDestroyContext(dpy, ctx); if (win) XDestroyWindow(dpy, win); if (dpy) XCloseDisplay(dpy);
    return 0;
}

/* libgl_prog33.c - OpenGL 3.3/4.2 Core Shaders, Uniforms, UBOs & GLX_ARB_create_context */
#include "libgl_core33.h"
#include <GL/glx.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GLXContext glXCreateContextAttribsARB(Display *dpy, GLXFBConfig cfg, GLXContext share, Bool direct, const int *attr) {
    (void)cfg; (void)attr;
    return glXCreateContext(dpy, NULL, share, direct);
}

void glGetIntegerv(GLenum pname, GLint *data) {
    if (!data) return;
    if (pname == GL_MAJOR_VERSION) { *data = 4; return; }
    if (pname == GL_MINOR_VERSION) { *data = 5; return; }
    if (pname == GL_NUM_EXTENSIONS) { *data = 18; return; }
    if (pname == GL_MAX_SAMPLES) { *data = 4; return; }
    if (pname == GL_MAX_COLOR_ATTACHMENTS) { *data = 4; return; }
    if (pname == GL_MAX_DRAW_BUFFERS) { *data = 4; return; }
    if (pname == GL_MAX_TEXTURE_IMAGE_UNITS) { *data = 8; return; }
    *data = 0;
}

const GLubyte *glGetStringi(GLenum name, GLuint index) {
    static const char *exts[18] = {
        "GL_ARB_vertex_array_object", "GL_ARB_uniform_buffer_object", "GL_ARB_framebuffer_object",
        "GL_ARB_draw_instanced", "GL_ARB_texture_multisample", "GL_EXT_texture_compression_s3tc",
        "GL_ARB_separate_shader_objects", "GL_ARB_explicit_attrib_location", "GL_ARB_compute_shader",
        "GL_ARB_shader_storage_buffer_object", "GL_ARB_buffer_storage", "GL_ARB_multi_draw_indirect",
        "GL_ARB_texture_storage", "GL_ARB_texture_float", "GL_ARB_texture_compression_rgtc",
        "GL_ARB_copy_image", "GL_ARB_sync", "GL_ARB_timer_query"
    };
    if (name == GL_EXTENSIONS && index < 18U) return (const GLubyte *)exts[index];
    return NULL;
}

GLuint glCreateShader(GLenum type) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k) return 0;
    for (GLuint i = 1; i < FGL_MAX_SH; i++) {
        if (!k->sh[i].used) { memset(&k->sh[i], 0, sizeof(k->sh[i])); k->sh[i].used = 1; k->sh[i].type = type; return i; }
    }
    return 0;
}

void glShaderSource(GLuint id, GLsizei cnt, const GLchar *const *str, const GLint *len) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || id == 0 || id >= FGL_MAX_SH || !k->sh[id].used || !str) return;
    size_t tot = 0;
    for (GLsizei i = 0; i < cnt; i++) tot += (len && len[i] >= 0) ? (size_t)len[i] : strlen(str[i]);
    free(k->sh[id].src); k->sh[id].src = (char *)malloc(tot + 1U);
    if (!k->sh[id].src) return;
    size_t pos = 0;
    for (GLsizei i = 0; i < cnt; i++) {
        size_t n = (len && len[i] >= 0) ? (size_t)len[i] : strlen(str[i]);
        memcpy(k->sh[id].src + pos, str[i], n); pos += n;
    }
    k->sh[id].src[pos] = 0;
}

void glCompileShader(GLuint id) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || id == 0 || id >= FGL_MAX_SH || !k->sh[id].used || !k->sh[id].src) return;
    k->sh[id].compiled = 1;
}

void glGetShaderiv(GLuint id, GLenum p, GLint *v) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!v) return;
    if (p == GL_COMPILE_STATUS) *v = (k && id < FGL_MAX_SH && k->sh[id].compiled) ? GL_TRUE : GL_FALSE;
    else *v = 0;
}
void glGetShaderInfoLog(GLuint id, GLsizei bs, GLsizei *len, GLchar *log) {
    (void)id; if (len) *len = 0; if (log && bs > 0) log[0] = 0;
}
void glDeleteShader(GLuint id) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (k && id > 0 && id < FGL_MAX_SH) { free(k->sh[id].src); memset(&k->sh[id], 0, sizeof(k->sh[id])); }
}

GLuint glCreateProgram(void) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!k) return 0;
    for (GLuint i = 1; i < FGL_MAX_PROGS; i++)
        if (!k->progs[i].used) { memset(&k->progs[i], 0, sizeof(k->progs[i])); k->progs[i].used = 1; return i; }
    return 0;
}
void glAttachShader(GLuint pid, GLuint sid) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || pid == 0 || pid >= FGL_MAX_PROGS || sid == 0 || sid >= FGL_MAX_SH) return;
    if (k->sh[sid].type == GL_VERTEX_SHADER) k->progs[pid].vs_id = sid;
    else if (k->sh[sid].type == GL_FRAGMENT_SHADER) k->progs[pid].fs_id = sid;
    else if (k->sh[sid].type == GL_COMPUTE_SHADER) k->progs[pid].cs_id = sid;
}
void glLinkProgram(GLuint pid) {
    fglx_ctx_t *c = fglx_cur(); fgl_core_t *k = fgl_core_get(c);
    if (!k || pid == 0 || pid >= FGL_MAX_PROGS || !k->progs[pid].used) return;
    fgl_prog_t *pr = &k->progs[pid];
    if (pr->cs_id && k->sh[pr->cs_id].src) {
        if (fsc_compile_glsl(k->sh[pr->cs_id].src, FSC_STAGE_COMP, NULL, &pr->cs) != 0) return;
        if (fermi_load_code(c->gpu, pr->cs.bin, pr->cs.bytes, &pr->cs_off) != 0) return;
        pr->vp = pr->cs; pr->vp_cb_words = (pr->cs.cb0_bytes + 3U) / 4U; pr->is_comp = pr->linked = 1; return;
    }
    if (!pr->vs_id || !pr->fs_id || !k->sh[pr->vs_id].src || !k->sh[pr->fs_id].src) return;
    if (fsc_compile_glsl(k->sh[pr->vs_id].src, FSC_STAGE_VP, NULL, &pr->vp) != 0) return;
    if (fsc_compile_glsl(k->sh[pr->fs_id].src, FSC_STAGE_FP, &pr->vp, &pr->fp) != 0) return;
    if (fermi_load_code(c->gpu, pr->vp.bin, pr->vp.bytes, &pr->vp_off) != 0) return;
    if (fermi_load_code(c->gpu, pr->fp.bin, pr->fp.bytes, &pr->fp_off) != 0) return;
    pr->vp_cb_words = (pr->vp.cb0_bytes + 3U) / 4U;
    pr->fp_cb_words = (pr->fp.cb0_bytes + 3U) / 4U;
    pr->linked = 1;
}
void glGetProgramiv(GLuint pid, GLenum p, GLint *v) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (!v) return;
    if (p == GL_LINK_STATUS) *v = (k && pid < FGL_MAX_PROGS && k->progs[pid].linked) ? GL_TRUE : GL_FALSE;
    else *v = 0;
}
void glGetProgramInfoLog(GLuint pid, GLsizei bs, GLsizei *len, GLchar *log) {
    (void)pid; if (len) *len = 0; if (log && bs > 0) log[0] = 0;
}
void glUseProgram(GLuint pid) {
    fgl_core_t *k = fgl_core_get(fglx_cur()); if (k) k->cur_prog = pid;
}
void glDeleteProgram(GLuint pid) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (k && pid > 0 && pid < FGL_MAX_PROGS) memset(&k->progs[pid], 0, sizeof(k->progs[pid]));
}

/* Uniform location encodes: bits [15:8]=fp_off/4+1, bits [7:0]=vp_off/4+1 (or 0x10000+unit for sampler) */
GLint glGetUniformLocation(GLuint pid, const GLchar *name) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || !name || pid == 0 || pid >= FGL_MAX_PROGS || !k->progs[pid].linked) return -1;
    fgl_prog_t *pr = &k->progs[pid];
    int vp_w = 0, fp_w = 0;
    for (uint32_t i = 0; i < pr->vp.n_unifs; i++)
        if (strcmp(pr->vp.unifs[i].name, name) == 0 && pr->vp.unifs[i].bank == 0) vp_w = (int)(pr->vp.unifs[i].slot / 4U) + 1;
    for (uint32_t i = 0; i < pr->fp.n_unifs; i++) {
        if (strcmp(pr->fp.unifs[i].name, name) == 0) {
            if (pr->fp.unifs[i].kind == FSC_VK_SAMP) return 0x10000 + (int)pr->fp.unifs[i].slot;
            if (pr->fp.unifs[i].bank == 0) fp_w = (int)(pr->fp.unifs[i].slot / 4U) + 1;
        }
    }
    return (vp_w || fp_w) ? ((fp_w << 8) | vp_w) : -1;
}

static void _set_u(GLint loc, const float *v, int n) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || loc < 0 || (loc & 0x10000) || k->cur_prog == 0 || k->cur_prog >= FGL_MAX_PROGS) return;
    fgl_prog_t *pr = &k->progs[k->cur_prog];
    int vw = (loc & 0xFF) - 1, fw = ((loc >> 8) & 0xFF) - 1;
    if (vw >= 0 && vw + n <= 64) memcpy(&pr->vp_cb0[vw], v, (size_t)n * 4U);
    if (fw >= 0 && fw + n <= 64) memcpy(&pr->fp_cb0[fw], v, (size_t)n * 4U);
}
void glUniform1i(GLint loc, GLint x) { float f = (float)x; _set_u(loc, &f, 1); }
void glUniform1f(GLint loc, GLfloat x) { _set_u(loc, &x, 1); }
void glUniform2f(GLint loc, GLfloat x, GLfloat y) { float v[2] = { x, y }; _set_u(loc, v, 2); }
void glUniform3f(GLint loc, GLfloat x, GLfloat y, GLfloat z) { float v[3] = { x, y, z }; _set_u(loc, v, 3); }
void glUniform4f(GLint loc, GLfloat x, GLfloat y, GLfloat z, GLfloat w) { float v[4] = { x, y, z, w }; _set_u(loc, v, 4); }
void glUniform3fv(GLint loc, GLsizei cnt, const GLfloat *v) { if (v && cnt > 0) _set_u(loc, v, 3); }
void glUniform4fv(GLint loc, GLsizei cnt, const GLfloat *v) { if (v && cnt > 0) _set_u(loc, v, 4); }
void glUniformMatrix4fv(GLint loc, GLsizei cnt, GLboolean tr, const GLfloat *m) {
    if (!m || cnt <= 0) return;
    float rm[16];
    if (tr) memcpy(rm, m, 64);
    else for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) rm[r * 4 + c] = m[c * 4 + r];
    _set_u(loc, rm, 16);
}
void glUniformMatrix3fv(GLint loc, GLsizei cnt, GLboolean tr, const GLfloat *m) {
    if (!m || cnt <= 0) return;
    float rm[12] = { 0 };
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) rm[r * 4 + c] = tr ? m[r * 3 + c] : m[c * 3 + r];
    _set_u(loc, rm, 12);
}

GLuint glGetUniformBlockIndex(GLuint pid, const GLchar *name) { (void)pid; (void)name; return 0; }
void glUniformBlockBinding(GLuint pid, GLuint idx, GLuint bind) { (void)pid; (void)idx; (void)bind; }
void glBindBufferBase(GLenum target, GLuint index, GLuint buf) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || buf >= FGL_MAX_BUFS) return;
    if (target == GL_SHADER_STORAGE_BUFFER && index < 8U) { k->ssbo_va[index] = k->bufs[buf].va; k->ssbo_sz[index] = (uint32_t)k->bufs[buf].size; return; }
    if (target != GL_UNIFORM_BUFFER || index < 1U || index > 4U) return;
    k->ubo_va[index - 1U] = k->bufs[buf].va;
    k->ubo_sz[index - 1U] = (uint32_t)k->bufs[buf].size;
}
void glBindBufferRange(GLenum target, GLuint index, GLuint buf, GLintptr off, GLsizeiptr sz) {
    fgl_core_t *k = fgl_core_get(fglx_cur());
    if (!k || target != GL_UNIFORM_BUFFER || index < 1U || index > 4U || buf >= FGL_MAX_BUFS) return;
    k->ubo_va[index - 1U] = k->bufs[buf].va + (uint64_t)off;
    k->ubo_sz[index - 1U] = (uint32_t)sz;
}

/* vkcube_wsi_spirv.h - Standard Khronos SPIR-V VP/FP Builders, 3D Cube Mesh & Math */
#ifndef VKCUBE_WSI_SPIRV_H
#define VKCUBE_WSI_SPIRV_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct { float p[4], n[4], c[4], uv[4]; } vkcube_vtx_t;

static inline uint32_t _spv_f2u(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static inline void _spv_op(uint32_t *w, size_t *n, uint16_t op, uint16_t cnt) { w[(*n)++] = ((uint32_t)cnt << 16) | op; }

/* Real SPIR-V Vertex Shader:
 *   gl_Position = u_mvp * in_pos;  out_nrm = normalize(u_model * in_nrm);  out_col = in_col; */
static size_t vkcube_build_spv_vp(uint32_t *w) {
    size_t n = 0;
    w[n++] = 0x07230203U; w[n++] = 0x00010000U; w[n++] = 0; w[n++] = 64; w[n++] = 0;
    _spv_op(w, &n, 17, 2); w[n++] = 1;                         /* Capability Shader */
    _spv_op(w, &n, 11, 5); w[n++] = 1; w[n++] = 0x4C534C47U; w[n++] = 0x6474732EU; w[n++] = 0x3035342EU; /* GLSL.std.450 */
    _spv_op(w, &n, 15, 5); w[n++] = 0; w[n++] = 2; w[n++] = 0x6E69616DU; w[n++] = 0; /* EntryPoint Vertex "main" */
    /* Decorations: BuiltIn Position (20), Locations (10..12, 21..22), Bindings (30=mvp@0, 31=model@64) */
    _spv_op(w, &n, 71, 4); w[n++] = 20; w[n++] = 11; w[n++] = 0;
    _spv_op(w, &n, 71, 4); w[n++] = 10; w[n++] = 30; w[n++] = 0;
    _spv_op(w, &n, 71, 4); w[n++] = 11; w[n++] = 30; w[n++] = 1;
    _spv_op(w, &n, 71, 4); w[n++] = 12; w[n++] = 30; w[n++] = 2;
    _spv_op(w, &n, 71, 4); w[n++] = 21; w[n++] = 30; w[n++] = 0;
    _spv_op(w, &n, 71, 4); w[n++] = 22; w[n++] = 30; w[n++] = 1;
    _spv_op(w, &n, 71, 4); w[n++] = 30; w[n++] = 33; w[n++] = 0;  /* Binding 0 -> CB0 +0 */
    _spv_op(w, &n, 71, 4); w[n++] = 31; w[n++] = 33; w[n++] = 4;  /* Binding 4 -> CB0 +64 */
    /* Types: 3=f32, 4=vec4, 5=mat4, 6=ptr_in_v4, 7=ptr_out_v4, 8=ptr_unif_m4 */
    _spv_op(w, &n, 22, 3); w[n++] = 3; w[n++] = 32;
    _spv_op(w, &n, 23, 4); w[n++] = 4; w[n++] = 3; w[n++] = 4;
    _spv_op(w, &n, 24, 4); w[n++] = 5; w[n++] = 4; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 6; w[n++] = 1; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 7; w[n++] = 3; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 8; w[n++] = 2; w[n++] = 5;
    /* Variables */
    _spv_op(w, &n, 59, 4); w[n++] = 6; w[n++] = 10; w[n++] = 1;
    _spv_op(w, &n, 59, 4); w[n++] = 6; w[n++] = 11; w[n++] = 1;
    _spv_op(w, &n, 59, 4); w[n++] = 6; w[n++] = 12; w[n++] = 1;
    _spv_op(w, &n, 59, 4); w[n++] = 7; w[n++] = 20; w[n++] = 3;
    _spv_op(w, &n, 59, 4); w[n++] = 7; w[n++] = 21; w[n++] = 3;
    _spv_op(w, &n, 59, 4); w[n++] = 7; w[n++] = 22; w[n++] = 3;
    _spv_op(w, &n, 59, 4); w[n++] = 8; w[n++] = 30; w[n++] = 2;
    _spv_op(w, &n, 59, 4); w[n++] = 8; w[n++] = 31; w[n++] = 2;
    /* Body: load inputs/mats, transform pos & normal, store outputs */
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 40; w[n++] = 10;
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 41; w[n++] = 11;
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 42; w[n++] = 12;
    _spv_op(w, &n, 61, 4); w[n++] = 5; w[n++] = 43; w[n++] = 30;
    _spv_op(w, &n, 61, 4); w[n++] = 5; w[n++] = 44; w[n++] = 31;
    _spv_op(w, &n, 145, 5); w[n++] = 4; w[n++] = 45; w[n++] = 43; w[n++] = 40; /* mvp * pos */
    _spv_op(w, &n, 145, 5); w[n++] = 4; w[n++] = 46; w[n++] = 44; w[n++] = 41; /* model * nrm */
    _spv_op(w, &n, 12, 6); w[n++] = 4; w[n++] = 47; w[n++] = 1; w[n++] = 69; w[n++] = 46; /* Normalize */
    _spv_op(w, &n, 62, 3); w[n++] = 20; w[n++] = 45;
    _spv_op(w, &n, 62, 3); w[n++] = 21; w[n++] = 47;
    _spv_op(w, &n, 62, 3); w[n++] = 22; w[n++] = 42;
    _spv_op(w, &n, 56, 1);
    return n;
}

/* Real SPIR-V Fragment Shader:
 *   N = normalize(in_nrm); L = normalize(u_light); diff = max(dot(N, L), 0.0);
 *   out_col = vec4((in_col * (diff * 0.80 + 0.24)).xyz, 1.0); */
static size_t vkcube_build_spv_fp(uint32_t *w) {
    size_t n = 0;
    w[n++] = 0x07230203U; w[n++] = 0x00010000U; w[n++] = 0; w[n++] = 64; w[n++] = 0;
    _spv_op(w, &n, 17, 2); w[n++] = 1;
    _spv_op(w, &n, 11, 5); w[n++] = 1; w[n++] = 0x4C534C47U; w[n++] = 0x6474732EU; w[n++] = 0x3035342EU;
    _spv_op(w, &n, 15, 5); w[n++] = 4; w[n++] = 2; w[n++] = 0x6E69616DU; w[n++] = 0; /* EntryPoint Fragment */
    _spv_op(w, &n, 71, 4); w[n++] = 10; w[n++] = 30; w[n++] = 0; /* in_nrm */
    _spv_op(w, &n, 71, 4); w[n++] = 11; w[n++] = 30; w[n++] = 1; /* in_col */
    _spv_op(w, &n, 71, 4); w[n++] = 20; w[n++] = 30; w[n++] = 0; /* out_rt0 */
    _spv_op(w, &n, 71, 4); w[n++] = 30; w[n++] = 33; w[n++] = 8; /* Binding 8 -> CB0 +128 (light_dir) */
    _spv_op(w, &n, 22, 3); w[n++] = 3; w[n++] = 32;
    _spv_op(w, &n, 23, 4); w[n++] = 4; w[n++] = 3; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 6; w[n++] = 1; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 7; w[n++] = 3; w[n++] = 4;
    _spv_op(w, &n, 32, 4); w[n++] = 8; w[n++] = 2; w[n++] = 4;
    _spv_op(w, &n, 43, 4); w[n++] = 3; w[n++] = 31; w[n++] = _spv_f2u(0.0f);
    _spv_op(w, &n, 43, 4); w[n++] = 3; w[n++] = 32; w[n++] = _spv_f2u(0.75f);
    _spv_op(w, &n, 43, 4); w[n++] = 3; w[n++] = 33; w[n++] = _spv_f2u(0.32f);
    _spv_op(w, &n, 43, 4); w[n++] = 3; w[n++] = 34; w[n++] = _spv_f2u(1.0f);
    _spv_op(w, &n, 59, 4); w[n++] = 6; w[n++] = 10; w[n++] = 1;
    _spv_op(w, &n, 59, 4); w[n++] = 6; w[n++] = 11; w[n++] = 1;
    _spv_op(w, &n, 59, 4); w[n++] = 7; w[n++] = 20; w[n++] = 3;
    _spv_op(w, &n, 59, 4); w[n++] = 8; w[n++] = 30; w[n++] = 2;
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 40; w[n++] = 10;
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 41; w[n++] = 11;
    _spv_op(w, &n, 61, 4); w[n++] = 4; w[n++] = 42; w[n++] = 30;
    _spv_op(w, &n, 12, 6); w[n++] = 4; w[n++] = 43; w[n++] = 1; w[n++] = 69; w[n++] = 40; /* N */
    _spv_op(w, &n, 12, 6); w[n++] = 4; w[n++] = 44; w[n++] = 1; w[n++] = 69; w[n++] = 42; /* L */
    _spv_op(w, &n, 148, 5); w[n++] = 3; w[n++] = 45; w[n++] = 43; w[n++] = 44;           /* dot(N,L) */
    _spv_op(w, &n, 12, 7); w[n++] = 3; w[n++] = 46; w[n++] = 1; w[n++] = 40; w[n++] = 45; w[n++] = 31; /* max(d,0) */
    _spv_op(w, &n, 133, 5); w[n++] = 3; w[n++] = 47; w[n++] = 46; w[n++] = 32;           /* d * 0.80 */
    _spv_op(w, &n, 129, 5); w[n++] = 3; w[n++] = 48; w[n++] = 47; w[n++] = 33;           /* + 0.24 */
    _spv_op(w, &n, 133, 5); w[n++] = 4; w[n++] = 49; w[n++] = 41; w[n++] = 48;           /* col * lit */
    _spv_op(w, &n, 81, 5); w[n++] = 3; w[n++] = 50; w[n++] = 49; w[n++] = 0;
    _spv_op(w, &n, 81, 5); w[n++] = 3; w[n++] = 51; w[n++] = 49; w[n++] = 1;
    _spv_op(w, &n, 81, 5); w[n++] = 3; w[n++] = 52; w[n++] = 49; w[n++] = 2;
    _spv_op(w, &n, 80, 7); w[n++] = 4; w[n++] = 53; w[n++] = 50; w[n++] = 51; w[n++] = 52; w[n++] = 34;
    _spv_op(w, &n, 62, 3); w[n++] = 20; w[n++] = 53;
    _spv_op(w, &n, 56, 1);
    return n;
}

static void vkcube_build_mesh(vkcube_vtx_t v[24], uint32_t idx[36]) {
    static const float fn[6][3] = { {0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0} };
    static const float fc[6][3] = { {0.95f,0.32f,0.22f},{0.22f,0.85f,0.42f},{0.24f,0.56f,0.98f},
                                    {0.98f,0.78f,0.18f},{0.82f,0.30f,0.92f},{0.18f,0.88f,0.86f} };
    static const float fp[6][4][3] = {
        {{-1,-1, 1},{ 1,-1, 1},{ 1, 1, 1},{-1, 1, 1}}, {{ 1,-1,-1},{-1,-1,-1},{-1, 1,-1},{ 1, 1,-1}},
        {{ 1,-1, 1},{ 1,-1,-1},{ 1, 1,-1},{ 1, 1, 1}}, {{-1,-1,-1},{-1,-1, 1},{-1, 1, 1},{-1, 1,-1}},
        {{-1, 1, 1},{ 1, 1, 1},{ 1, 1,-1},{-1, 1,-1}}, {{-1,-1,-1},{ 1,-1,-1},{ 1,-1, 1},{-1,-1, 1}},
    };
    for (uint32_t f = 0; f < 6; f++) {
        for (uint32_t k = 0; k < 4; k++) {
            vkcube_vtx_t *o = &v[f * 4 + k];
            o->p[0] = fp[f][k][0]; o->p[1] = fp[f][k][1]; o->p[2] = fp[f][k][2]; o->p[3] = 1.0f;
            o->n[0] = fn[f][0];    o->n[1] = fn[f][1];    o->n[2] = fn[f][2];    o->n[3] = 0.0f;
            o->c[0] = fc[f][0];    o->c[1] = fc[f][1];    o->c[2] = fc[f][2];    o->c[3] = 1.0f;
            o->uv[0] = (k == 1 || k == 2) ? 1.0f : 0.0f; o->uv[1] = (k >= 2) ? 1.0f : 0.0f;
            o->uv[2] = 0.0f; o->uv[3] = 0.0f;
        }
        uint32_t b = f * 4, o = f * 6;
        idx[o] = b; idx[o + 1] = b + 1; idx[o + 2] = b + 2;
        idx[o + 3] = b; idx[o + 4] = b + 2; idx[o + 5] = b + 3;
    }
}

static void vkcube_mul4(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
    memcpy(out, r, sizeof(r));
}

static void vkcube_make_mats(float ay, float ax, float aspect, float mvp[16], float model[16]) {
    float cy = cosf(ay), sy = sinf(ay), cx = cosf(ax), sx = sinf(ax);
    float ry[16] = { cy,0,sy,0, 0,1,0,0, -sy,0,cy,0, 0,0,0,1 };
    float rx[16] = { 1,0,0,0, 0,cx,-sx,0, 0,sx,cx,0, 0,0,0,1 };
    vkcube_mul4(model, rx, ry);
    float view[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,-4.4f, 0,0,0,1 };
    float f = 1.0f / tanf(0.85f * 0.5f), zn = 0.1f, zf = 50.0f;
    float proj[16] = { f / aspect,0,0,0, 0,f,0,0, 0,0,zf / (zn - zf),(zf * zn) / (zn - zf), 0,0,-1,0 };
    float mv[16]; vkcube_mul4(mv, view, model); vkcube_mul4(mvp, proj, mv);
}

#endif

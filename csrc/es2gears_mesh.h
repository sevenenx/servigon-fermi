/* es2gears_mesh.h - Standard 3D Gear Geometry & Column-Major OpenGL Math */
#ifndef ES2GEARS_MESH_H
#define ES2GEARS_MESH_H

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { float x, y, z, nx, ny, nz; } gear_vtx_t;

typedef struct {
    gear_vtx_t *v;
    int         n, cap;
} gear_mesh_t;

static void _gpush(gear_mesh_t *m, float x, float y, float z, float nx, float ny, float nz) {
    if (m->n >= m->cap) {
        m->cap = m->cap ? m->cap * 2 : 1024;
        m->v = (gear_vtx_t *)realloc(m->v, (size_t)m->cap * sizeof(gear_vtx_t));
    }
    m->v[m->n++] = (gear_vtx_t){ x, y, z, nx, ny, nz };
}

static void _gquad(gear_mesh_t *m, const float a[3], const float b[3], const float c[3], const float d[3],
                   float nx, float ny, float nz) {
    _gpush(m, a[0], a[1], a[2], nx, ny, nz); _gpush(m, b[0], b[1], b[2], nx, ny, nz); _gpush(m, c[0], c[1], c[2], nx, ny, nz);
    _gpush(m, a[0], a[1], a[2], nx, ny, nz); _gpush(m, c[0], c[1], c[2], nx, ny, nz); _gpush(m, d[0], d[1], d[2], nx, ny, nz);
}

static void es2_build_gear(gear_mesh_t *m, float r0, float r1, float r2, float width, int teeth) {
    memset(m, 0, sizeof(*m));
    float hw = width * 0.5f, da = 2.0f * (float)M_PI / (float)teeth / 4.0f;
    for (int i = 0; i < teeth; i++) {
        float a0 = (float)i * 2.0f * (float)M_PI / (float)teeth;
        float a1 = a0 + da, a2 = a0 + 2.0f * da, a3 = a0 + 3.0f * da, a4 = a0 + 4.0f * da;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float c2 = cosf(a2), s2 = sinf(a2), c3 = cosf(a3), s3 = sinf(a3), c4 = cosf(a4), s4 = sinf(a4);
        /* Front face ring + tooth */
        float p0[3] = { r0*c0, r0*s0, hw }, p1[3] = { r1*c0, r1*s0, hw }, p2[3] = { r1*c3, r1*s3, hw }, p3[3] = { r0*c4, r0*s4, hw };
        float p4[3] = { r1*c4, r1*s4, hw };
        _gquad(m, p0, p1, p2, p3, 0, 0, 1); _gquad(m, p3, p2, p4, p3, 0, 0, 1);
        float t0[3] = { r1*c0, r1*s0, hw }, t1[3] = { r2*c1, r2*s1, hw }, t2[3] = { r2*c2, r2*s2, hw }, t3[3] = { r1*c3, r1*s3, hw };
        _gquad(m, t0, t1, t2, t3, 0, 0, 1);
        /* Back face ring + tooth */
        float b0[3] = { r0*c0, r0*s0, -hw }, b1[3] = { r1*c0, r1*s0, -hw }, b2[3] = { r1*c3, r1*s3, -hw }, b3[3] = { r0*c4, r0*s4, -hw };
        float b4[3] = { r1*c4, r1*s4, -hw };
        _gquad(m, b3, b2, b1, b0, 0, 0, -1); _gquad(m, b3, b4, b2, b3, 0, 0, -1);
        float bt0[3] = { r1*c0, r1*s0, -hw }, bt1[3] = { r2*c1, r2*s1, -hw }, bt2[3] = { r2*c2, r2*s2, -hw }, bt3[3] = { r1*c3, r1*s3, -hw };
        _gquad(m, bt3, bt2, bt1, bt0, 0, 0, -1);
        /* Outward faces of tooth & valley */
        float u = r2*c1 - r1*c0, v = r2*s1 - r1*s0, len = sqrtf(u*u + v*v);
        _gquad(m, t0, bt0, bt1, t1, v / len, -u / len, 0);
        _gquad(m, t1, bt1, bt2, t2, cosf(a1 + da*0.5f), sinf(a1 + da*0.5f), 0);
        u = r1*c3 - r2*c2; v = r1*s3 - r2*s2; len = sqrtf(u*u + v*v);
        _gquad(m, t2, bt2, bt3, t3, v / len, -u / len, 0);
        _gquad(m, t3, bt3, b4, p4, cosf(a3 + da*0.5f), sinf(a3 + da*0.5f), 0);
        /* Inner hub cylinder */
        _gquad(m, b0, p0, p3, b3, -c0, -s0, 0);
    }
}

/* Standard OpenGL column-major 4x4 matrix helpers */
static void cm_ident(float m[16]) { memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1.0f; }
static void cm_mul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            r[col * 4 + row] = a[0*4 + row]*b[col*4 + 0] + a[1*4 + row]*b[col*4 + 1]
                             + a[2*4 + row]*b[col*4 + 2] + a[3*4 + row]*b[col*4 + 3];
    memcpy(out, r, 64);
}
static void cm_frustum(float m[16], float l, float r, float b, float t, float n, float f) {
    memset(m, 0, 64);
    m[0] = 2*n/(r-l); m[5] = 2*n/(t-b); m[8] = (r+l)/(r-l); m[9] = (t+b)/(t-b);
    m[10] = -(f+n)/(f-n); m[11] = -1.0f; m[14] = -2*f*n/(f-n);
}
static void cm_trans(float m[16], float x, float y, float z) {
    float t[16]; cm_ident(t); t[12] = x; t[13] = y; t[14] = z; cm_mul(m, m, t);
}
static void cm_rot(float m[16], float deg, float x, float y, float z) {
    float rad = deg * (float)M_PI / 180.0f, c = cosf(rad), s = sinf(rad), ic = 1.0f - c;
    float l = sqrtf(x*x + y*y + z*z); x /= l; y /= l; z /= l;
    float r[16] = {
        x*x*ic+c,   y*x*ic+z*s, z*x*ic-y*s, 0,
        x*y*ic-z*s, y*y*ic+c,   z*y*ic+x*s, 0,
        x*z*ic+y*s, y*z*ic-x*s, z*z*ic+c,   0,
        0,          0,          0,          1
    };
    cm_mul(m, m, r);
}

#endif

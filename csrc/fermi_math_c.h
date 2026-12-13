/* fermi_math_c.h - Shared C 4x4 Matrix Math, Procedural Textures & Indexed Meshes */
#ifndef FERMI_MATH_C_H
#define FERMI_MATH_C_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static inline void fm_ident(float m[16]) {
    memset(m, 0, 64);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static inline void fm_mul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = a[i * 4 + 0] * b[0 + j] + a[i * 4 + 1] * b[4 + j]
                         + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
    memcpy(out, r, 64);
}

static inline void fm_translate(float m[16], float x, float y, float z) {
    fm_ident(m); m[3] = x; m[7] = y; m[11] = z;
}

static inline void fm_rot_xy(float m[16], float rx, float ry) {
    float cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry);
    float mx[16] = { 1,0,0,0, 0,cx,-sx,0, 0,sx,cx,0, 0,0,0,1 };
    float my[16] = { cy,0,sy,0, 0,1,0,0, -sy,0,cy,0, 0,0,0,1 };
    fm_mul(m, mx, my);
}

static inline void fm_look_at(float m[16], const float e[3], const float c[3]) {
    float fx = c[0]-e[0], fy = c[1]-e[1], fz = c[2]-e[2];
    float fl = sqrtf(fx*fx + fy*fy + fz*fz); fx /= fl; fy /= fl; fz /= fl;
    float sx = -fz, sy = 0.0f, sz = fx;
    float sl = sqrtf(sx*sx + sz*sz); sx /= sl; sz /= sl;
    float ux = sy*fz - sz*fy, uy = sz*fx - sx*fz, uz = sx*fy - sy*fx;
    float r[16] = {
        sx, sy, sz, -(sx*e[0] + sy*e[1] + sz*e[2]),
        ux, uy, uz, -(ux*e[0] + uy*e[1] + uz*e[2]),
       -fx,-fy,-fz,  (fx*e[0] + fy*e[1] + fz*e[2]),
        0,  0,  0,  1
    };
    memcpy(m, r, 64);
}

static inline void fm_persp(float m[16], float fov_deg, float asp, float zn, float zf) {
    float f = 1.0f / tanf(fov_deg * 3.14159265f / 360.0f);
    memset(m, 0, 64);
    m[0] = f / asp; m[5] = f;
    m[10] = (zf + zn) / (zn - zf); m[11] = (2.0f * zf * zn) / (zn - zf);
    m[14] = -1.0f;
}

static inline uint32_t fm_make_torus(float **vout, uint32_t **iout, int nu, int nv, float R, float r) {
    uint32_t nvtx = (uint32_t)((nu + 1) * (nv + 1));
    uint32_t nidx = (uint32_t)(nu * nv * 6);
    float *v = (float *)calloc(nvtx * 16, sizeof(float));
    uint32_t *idx = (uint32_t *)malloc(nidx * sizeof(uint32_t));
    uint32_t k = 0;
    for (int i = 0; i <= nu; i++) {
        float u = 6.2831853f * (float)i / (float)nu, cu = cosf(u), su = sinf(u);
        for (int j = 0; j <= nv; j++) {
            float t = 6.2831853f * (float)j / (float)nv, ct = cosf(t), st = sinf(t);
            float *p = v + (k++) * 16;
            p[0]=(R+r*ct)*cu; p[1]=r*st; p[2]=(R+r*ct)*su; p[3]=1.0f;
            p[4]=ct*cu; p[5]=st; p[6]=ct*su; p[7]=0.0f;
            p[8]=0.55f+0.40f*cosf(u); p[9]=0.50f+0.35f*sinf(u+1.4f); p[10]=0.62f+0.35f*sinf(t+2.4f); p[11]=1.0f;
            p[12]=4.0f*(float)i/(float)nu; p[13]=2.0f*(float)j/(float)nv;
        }
    }
    uint32_t s = (uint32_t)(nv + 1), q = 0;
    for (int i = 0; i < nu; i++)
        for (int j = 0; j < nv; j++) {
            uint32_t a = (uint32_t)i*s + (uint32_t)j, b = a + s, c = b + 1, d = a + 1;
            idx[q++]=a; idx[q++]=b; idx[q++]=c; idx[q++]=a; idx[q++]=c; idx[q++]=d;
        }
    *vout = v; *iout = idx;
    return nidx;
}

static inline uint32_t fm_make_sphere(float **vout, uint32_t **iout, int lat, int lon, float rad,
                                      float cr, float cg, float cb) {
    uint32_t nvtx = (uint32_t)((lat + 1) * (lon + 1));
    uint32_t nidx = (uint32_t)(lat * lon * 6);
    float *v = (float *)calloc(nvtx * 16, sizeof(float));
    uint32_t *idx = (uint32_t *)malloc(nidx * sizeof(uint32_t));
    uint32_t k = 0;
    for (int i = 0; i <= lat; i++) {
        float th = 3.14159265f * (float)i / (float)lat, st = sinf(th), ct = cosf(th);
        for (int j = 0; j <= lon; j++) {
            float ph = 6.2831853f * (float)j / (float)lon;
            float nx = st * cosf(ph), ny = ct, nz = st * sinf(ph);
            float *p = v + (k++) * 16;
            p[0]=rad*nx; p[1]=rad*ny; p[2]=rad*nz; p[3]=1.0f;
            p[4]=nx; p[5]=ny; p[6]=nz; p[7]=0.0f;
            p[8]=cr; p[9]=cg; p[10]=cb; p[11]=1.0f;
            p[12]=(float)j/(float)lon; p[13]=(float)i/(float)lat;
        }
    }
    uint32_t s = (uint32_t)(lon + 1), q = 0;
    for (int i = 0; i < lat; i++)
        for (int j = 0; j < lon; j++) {
            uint32_t a = (uint32_t)i*s + (uint32_t)j, b = a + s, c = b + 1, d = a + 1;
            idx[q++]=a; idx[q++]=b; idx[q++]=c; idx[q++]=a; idx[q++]=c; idx[q++]=d;
        }
    *vout = v; *iout = idx;
    return nidx;
}

static inline void fm_make_checker_rgba(uint8_t *buf, int w, int h, int cells) {
    int cs = w / cells;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int chk = ((x / cs) ^ (y / cs)) & 1;
            uint8_t *p = buf + (y * w + x) * 4;
            if (chk) { p[0] = 235; p[1] = 210; p[2] = 175; p[3] = 255; }
            else     { p[0] = 32;  p[1] = 88;  p[2] = 148; p[3] = 255; }
        }
}

#endif

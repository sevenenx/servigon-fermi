/* vk_game_demo_mesh.h - Row-Major Math, 32B-Stride Cube/Floor/Quad Meshes & Wayland Window */
#ifndef VK_GAME_DEMO_MESH_H
#define VK_GAME_DEMO_MESH_H

#include "xdg-shell-client-protocol.h"
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <wayland-client.h>

typedef struct { float px, py, pz, nx, ny, nz, u, v; } vkg_vtx_t; /* 32B compact game vertex! */

typedef struct {
    struct wl_display *dpy; struct wl_compositor *comp; struct xdg_wm_base *wm;
    struct wl_surface *surf; struct xdg_surface *xs; struct xdg_toplevel *top; int cfg;
} vkg_wl_t;

static void _vkg_ping(void *d, struct xdg_wm_base *w, uint32_t s) { (void)d; xdg_wm_base_pong(w, s); }
static const struct xdg_wm_base_listener _vkg_wm_ls = { .ping = _vkg_ping };
static void _vkg_cfg(void *d, struct xdg_surface *xs, uint32_t s) { xdg_surface_ack_configure(xs, s); ((vkg_wl_t *)d)->cfg = 1; }
static const struct xdg_surface_listener _vkg_xs_ls = { .configure = _vkg_cfg };
static void _vkg_reg(void *d, struct wl_registry *r, uint32_t n, const char *iface, uint32_t v) {
    (void)v; vkg_wl_t *w = (vkg_wl_t *)d;
    if (strcmp(iface, wl_compositor_interface.name) == 0) w->comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
    else if (strcmp(iface, xdg_wm_base_interface.name) == 0) { w->wm = wl_registry_bind(r, n, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(w->wm, &_vkg_wm_ls, w); }
}
static void _vkg_rem(void *d, struct wl_registry *r, uint32_t n) { (void)d; (void)r; (void)n; }
static const struct wl_registry_listener _vkg_reg_ls = { .global = _vkg_reg, .global_remove = _vkg_rem };

static int vkg_open_wl(vkg_wl_t *w) {
    memset(w, 0, sizeof(*w)); w->dpy = wl_display_connect(NULL);
    if (!w->dpy) return -1;
    struct wl_registry *reg = wl_display_get_registry(w->dpy);
    wl_registry_add_listener(reg, &_vkg_reg_ls, w); wl_display_roundtrip(w->dpy); wl_registry_destroy(reg);
    if (!w->comp || !w->wm) return -1;
    w->surf = wl_compositor_create_surface(w->comp); w->xs = xdg_wm_base_get_xdg_surface(w->wm, w->surf);
    xdg_surface_add_listener(w->xs, &_vkg_xs_ls, w); w->top = xdg_surface_get_toplevel(w->xs);
    xdg_toplevel_set_title(w->top, "Fermi-Servigon Vulkan 1.1+ Game Pipeline (Shadow+MSAA4+DXT1+Cube+Indirect)");
    wl_surface_commit(w->surf);
    while (!w->cfg && wl_display_dispatch(w->dpy) != -1) {}
    return 0;
}
static void vkg_close_wl(vkg_wl_t *w) {
    if (w->top) xdg_toplevel_destroy(w->top);
    if (w->xs) xdg_surface_destroy(w->xs);
    if (w->surf) wl_surface_destroy(w->surf);
    if (w->wm) xdg_wm_base_destroy(w->wm);
    if (w->comp) wl_compositor_destroy(w->comp);
    if (w->dpy) wl_display_disconnect(w->dpy);
}

/* Row-major 4x4 helpers matching SPIR-V OpMatrixTimesVector */
static void vkg_mul4(float o[16], const float a[16], const float b[16]) {
    float r[16];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
        r[i*4+j] = a[i*4]*b[j] + a[i*4+1]*b[4+j] + a[i*4+2]*b[8+j] + a[i*4+3]*b[12+j];
    memcpy(o, r, 64);
}
static void vkg_persp(float m[16], float fovy, float asp, float zn, float zf) {
    memset(m, 0, 64); float f = 1.0f / tanf(fovy * 0.5f);
    m[0] = f / asp; m[5] = f; m[10] = (zf + zn) / (zn - zf); m[11] = (2.0f * zf * zn) / (zn - zf); m[14] = -1.0f;
}
static void vkg_lookat(float m[16], const float e[3], const float t[3]) {
    float f[3] = { t[0]-e[0], t[1]-e[1], t[2]-e[2] }, fl = sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);
    f[0]/=fl; f[1]/=fl; f[2]/=fl;
    float s[3] = { -f[2], 0, f[0] }, sl = sqrtf(s[0]*s[0]+s[2]*s[2]); s[0]/=sl; s[2]/=sl;
    float u[3] = { s[1]*f[2]-s[2]*f[1], s[2]*f[0]-s[0]*f[2], s[0]*f[1]-s[1]*f[0] };
    memset(m, 0, 64);
    m[0]=s[0]; m[1]=s[1]; m[2]=s[2];    m[3]=-(s[0]*e[0]+s[1]*e[1]+s[2]*e[2]);
    m[4]=u[0]; m[5]=u[1]; m[6]=u[2];    m[7]=-(u[0]*e[0]+u[1]*e[1]+u[2]*e[2]);
    m[8]=-f[0]; m[9]=-f[1]; m[10]=-f[2]; m[11]=f[0]*e[0]+f[1]*e[1]+f[2]*e[2]; m[15]=1.0f;
}

static void vkg_build_cube(vkg_vtx_t v[24], uint32_t ib[36]) {
    static const float N[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    static const float U[6][3] = {{0,0,-1},{0,0,1},{1,0,0},{1,0,0},{1,0,0},{-1,0,0}};
    static const float V[6][3] = {{0,1,0},{0,1,0},{0,0,-1},{0,0,1},{0,1,0},{0,1,0}};
    for (int f = 0; f < 6; f++) {
        for (int c = 0; c < 4; c++) {
            float su = (c == 1 || c == 2) ? 0.42f : -0.42f, sv = (c >= 2) ? 0.42f : -0.42f;
            vkg_vtx_t *p = &v[f*4 + c];
            p->px = N[f][0]*0.42f + U[f][0]*su + V[f][0]*sv; p->py = N[f][1]*0.42f + U[f][1]*su + V[f][1]*sv;
            p->pz = N[f][2]*0.42f + U[f][2]*su + V[f][2]*sv; p->nx = N[f][0]; p->ny = N[f][1]; p->nz = N[f][2];
            p->u = (c == 1 || c == 2) ? 1.0f : 0.0f; p->v = (c >= 2) ? 1.0f : 0.0f;
        }
        uint32_t b = (uint32_t)(f * 4);
        ib[f*6+0]=b; ib[f*6+1]=b+1; ib[f*6+2]=b+2; ib[f*6+3]=b; ib[f*6+4]=b+2; ib[f*6+5]=b+3;
    }
}

static void vkg_build_textures(uint8_t dxt1[16*16*8], uint8_t cube[6*32*32*4]) {
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        uint8_t *b = dxt1 + (y*16 + x)*8; int k = ((x>>1) ^ (y>>1)) & 1;
        uint16_t c0 = k ? 0xF81FU : 0x07FFU, c1 = k ? 0xFD20U : 0x03DFU; /* Crimson/Gold & Cyan/Steel */
        uint32_t ix = 0x55AA55AAU; memcpy(b, &c0, 2); memcpy(b+2, &c1, 2); memcpy(b+4, &ix, 4);
    }
    static const uint8_t skyc[6][3] = {{70,95,185},{60,85,175},{25,65,195},{40,45,65},{95,120,210},{55,80,165}};
    for (int f = 0; f < 6; f++) for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        uint8_t *q = cube + ((f*32 + y)*32 + x)*4; float g = 0.65f + 0.35f * (float)y / 31.0f;
        q[0] = (uint8_t)(skyc[f][0]*g); q[1] = (uint8_t)(skyc[f][1]*g); q[2] = (uint8_t)(skyc[f][2]*g); q[3] = 255;
    }
}

typedef struct {
    VkResult (*createBuf)(VkDevice, const VkBufferCreateInfo *, const void *, VkBuffer *);
    void (*getBReq)(VkDevice, VkBuffer, VkMemoryRequirements *);
    VkResult (*allocM)(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *);
    VkResult (*bindB)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
    VkResult (*mapM)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void **);
    void (*unmapM)(VkDevice, VkDeviceMemory);
} vkg_mem_fn_t;

static VkBuffer vkg_mk_buf(VkDevice dev, const vkg_mem_fn_t *m, const void *src, size_t sz, VkFlags usage, VkDeviceMemory *om) {
    VkBuffer b = NULL; VkDeviceMemory mem = NULL; VkMemoryRequirements req; void *p = NULL;
    VkBufferCreateInfo ci = { 12, NULL, 0, sz, usage, 0, 0, NULL }; m->createBuf(dev, &ci, NULL, &b);
    m->getBReq(dev, b, &req); VkMemoryAllocateInfo ai = { 5, NULL, req.size, 0 };
    m->allocM(dev, &ai, NULL, &mem); m->bindB(dev, b, mem, 0);
    if (src) { m->mapM(dev, mem, 0, sz, 0, &p); memcpy(p, src, sz); m->unmapM(dev, mem); }
    if (om) *om = mem;
    return b;
}

#endif

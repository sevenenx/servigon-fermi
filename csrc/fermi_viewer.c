/* fermi_viewer.c - Real-Time GF108M 0x9197 3D Presenter (Wayland wl_shm + X11 XShm) */
#include "fermi.h"
#include "fermi_math_c.h"
#include "fermi_viewer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double _now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static fermi_mesh_t _up_mesh(fermi_ctx_t *g, const float *v, size_t vsz, const uint32_t *idx, uint32_t ni) {
    fermi_mesh_t m = { 0, vsz, 0, (size_t)ni * 4U, ni };
    m.v_va = fermi_alloc(g, vsz, 256, 0);
    m.i_va = fermi_alloc(g, m.i_bytes, 256, 0);
    if (m.v_va) fermi_write(g, m.v_va, v, vsz);
    if (m.i_va) fermi_write(g, m.i_va, idx, m.i_bytes);
    return m;
}

static void _make_floor(fermi_ctx_t *g, fermi_mesh_t *m) {
    const float s = 3.2f, y = -1.05f, r = 3.0f;
    float v[4 * 16] = {
        -s,y, s,1, 0,1,0,0, 1,1,1,1, 0,0,0,0,  s,y, s,1, 0,1,0,0, 1,1,1,1, r,0,0,0,
         s,y,-s,1, 0,1,0,0, 1,1,1,1, r,r,0,0, -s,y,-s,1, 0,1,0,0, 1,1,1,1, 0,r,0,0
    };
    uint32_t idx[6] = { 0, 1, 2, 0, 2, 3 };
    *m = _up_mesh(g, v, sizeof(v), idx, 6);
}

static void _build_objs(fermi_3d_obj_t o[3], const fermi_mesh_t ms[3], uint32_t tex,
                        const float VP[16], float t) {
    float M0[16], M1[16], M2[16], T[16], R[16];
    memset(o, 0, sizeof(fermi_3d_obj_t) * 3);
    /* Front-to-back Early-Z order: torus, ruby sphere, textured checkerboard floor */
    fm_translate(T, -0.18f, 0.12f, 0.0f); fm_rot_xy(R, 0.55f + t * 0.7f, t * 1.1f); fm_mul(M0, T, R);
    o[0].mesh = ms[0]; fm_mul(o[0].mvp, VP, M0); memcpy(o[0].model, M0, 64);
    o[0].ambient = 0.16f; o[0].diffuse = 0.84f; o[0].specular = 0.90f; o[0].tex_weight = 0.20f;
    o[0].alpha = 1.0f; o[0].tex_slot = tex; o[0].flags = 1 | 4 | 8;

    fm_translate(M1, 0.65f * cosf(t * 0.9f), -0.05f + 0.18f * sinf(t * 1.3f), 0.35f * sinf(t * 0.9f));
    o[1].mesh = ms[1]; fm_mul(o[1].mvp, VP, M1); memcpy(o[1].model, M1, 64);
    o[1].ambient = 0.18f; o[1].diffuse = 0.82f; o[1].specular = 0.95f; o[1].tex_weight = 0.0f;
    o[1].alpha = 1.0f; o[1].tex_slot = tex; o[1].flags = 1 | 4 | 8;

    fm_ident(M2);
    o[2].mesh = ms[2]; fm_mul(o[2].mvp, VP, M2); memcpy(o[2].model, M2, 64);
    o[2].ambient = 0.24f; o[2].diffuse = 0.76f; o[2].specular = 0.20f; o[2].tex_weight = 1.0f;
    o[2].alpha = 1.0f; o[2].tex_slot = tex; o[2].flags = 1 | 4 | 8;
}

int main(int argc, char **argv) {
    const char *sock = getenv("FERMI_SOCK");
    const char *sdir = getenv("FERMI_SHADER_DIR");
    const char *backend = "auto";
    uint32_t W = 1280, H = 720, hframes = 0, wframes = 0;
    int full_rgba = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--shaders") == 0 && i + 1 < argc) sdir = argv[++i];
        else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) backend = argv[++i];
        else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) W = (uint32_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) H = (uint32_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--headless-frames") == 0 && i + 1 < argc) hframes = (uint32_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--window-frames") == 0 && i + 1 < argc) wframes = (uint32_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--full-rgba") == 0) full_rgba = 1;
    }
    if (!sock) sock = "/tmp/fermi_drv.sock";
    if (!sdir) sdir = FERMI_DEFAULT_DIST_DIR;
    if (hframes == 0 && wframes == 0) wframes = 60;

    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) { fprintf(stderr, "[fermi-viewer] cannot connect %s\n", sock); return 1; }
    fermi_boost(gpu, 1U);
    fermi_3d_state_t st;
    if (fermi_3d_init(gpu, &st, W, H, sdir) != 0) { fprintf(stderr, "3d_init fail\n"); return 1; }

    uint8_t *chk = (uint8_t *)malloc(256 * 256 * 4);
    fm_make_checker_rgba(chk, 256, 256, 8);
    uint32_t tex = 0;
    fermi_3d_upload_tex(gpu, &st, 256, 256, chk, 1, &tex);
    free(chk);

    float *vt = NULL, *vs = NULL; uint32_t *it = NULL, *is = NULL;
    uint32_t nt = fm_make_torus(&vt, &it, 48, 24, 0.88f, 0.34f);
    uint32_t ns = fm_make_sphere(&vs, &is, 24, 36, 0.56f, 0.95f, 0.30f, 0.16f);
    fermi_mesh_t ms[3];
    ms[0] = _up_mesh(gpu, vt, 49U * 25U * 64U, it, nt);
    ms[1] = _up_mesh(gpu, vs, 25U * 37U * 64U, is, ns);
    _make_floor(gpu, &ms[2]);
    free(vt); free(it); free(vs); free(is);
    uint32_t total_tris = (nt + ns + 6U) / 3U;

    float eye[3] = { 0, 1.35f, 3.8f }, ctr[3] = { 0, -0.05f, 0 }, light[3] = { 0.45f, 0.72f, 0.53f };
    float clr[4] = { 0.03f, 0.05f, 0.11f, 1.0f }, P[16], V[16], VP[16];
    fm_persp(P, 46.0f, (float)W / (float)H, 0.1f, 30.0f);
    fm_look_at(V, eye, ctr); fm_mul(VP, P, V);
    fermi_3d_obj_t objs[3];

    if (hframes > 0) {
        uint64_t gns_sum = 0, gns = 0;
        double t0 = _now_s();
        for (uint32_t f = 0; f < hframes; f++) {
            _build_objs(objs, ms, tex, VP, (float)f * 0.06f);
            if (fermi_3d_render(gpu, &st, objs, 3, light, eye, clr, 1, &gns) != 0) return 1;
            gns_sum += gns;
        }
        double dt = _now_s() - t0;
        uint8_t *chkfb = (uint8_t *)malloc((size_t)W * H * 4U);
        fermi_3d_read_rgba(gpu, &st, chkfb);
        uint32_t lit = 0;
        for (size_t o = 0; o < (size_t)W * H * 4U; o += 4)
            if (chkfb[o] > 40 || chkfb[o + 1] > 45 || chkfb[o + 2] > 55) lit++;
        free(chkfb);
        fermi_info_t inf; fermi_info(gpu, &inf);
        double fps = (double)hframes / dt;
        double gfps = (double)hframes / ((double)gns_sum * 1e-9);
        printf("[VIEWER-HEADLESS] %ux%u %u frames: %.1f FPS wall (%.1f FPS GPU+Detile), %.2f Mtri/s, lit=%u, %u MHz, %uC\n",
               W, H, hframes, fps, gfps, (fps * total_tris) / 1e6, lit, inf.mhz, inf.therm_c);
        if (lit < 50000U) { fprintf(stderr, "headless image check failed\n"); return 1; }
    }

    if (wframes > 0) {
        int is_wl = 0;
        fv_win_t *win = NULL;
        const char *init_title = "Fermi-Servigon GF108M 0x9197 Live 3D";
        if (strcmp(backend, "x11") != 0) { win = fv_wl_open(W, H, init_title); if (win) is_wl = 1; }
        if (!win && strcmp(backend, "wayland") != 0) win = fv_x11_open(W, H, init_title);
        if (!win) { fprintf(stderr, "[fermi-viewer] no Wayland/X11 display available\n"); return 1; }

        fermi_prime_t pm;
        int use_pm = (!full_rgba && (W % 128U) == 0 && (H % 16U) == 0 && fermi_prime_init(gpu, &pm, W, W, H, 1, sdir) == 0);
        uint32_t *xrgb = (uint32_t *)malloc((size_t)W * H * 4U);
        uint8_t *raw = (uint8_t *)malloc((size_t)W * H * 4U);
        uint64_t gns_sum = 0, gns = 0;
        double t0 = _now_s();
        uint32_t done = 0;
        fermi_info_t inf; fermi_info(gpu, &inf);
        for (uint32_t f = 0; f < wframes; f++) {
            if (is_wl ? fv_wl_poll_closed(win) : fv_x11_poll_closed(win)) break;
            _build_objs(objs, ms, tex, VP, (float)f * 0.08f);
            if (fermi_3d_render(gpu, &st, objs, 3, light, eye, clr, 1, &gns) != 0) break;
            gns_sum += gns;
            if (use_pm) {
                fermi_prime_present_xrgb(gpu, &pm, st.fb_va, xrgb);
            } else {
                fermi_3d_read_rgba(gpu, &st, raw);
                fv_rgba_to_xrgb(xrgb, raw, (size_t)W * H);
            }
            done++;
            char title[160] = { 0 };
            if ((f % 10U) == 9U) {
                fermi_info(gpu, &inf);
                double el = _now_s() - t0;
                double pfps = (el > 1e-4) ? ((double)done / el) : 0.0;
                double gfps = (gns_sum > 0) ? ((double)done / ((double)gns_sum * 1e-9)) : 0.0;
                snprintf(title, sizeof(title), "Fermi-Servigon GF108M [%s %ux%u] GPU %.0f FPS | Win %.1f FPS | %.2f Mtri/s | %u MHz | %uC",
                         is_wl ? "Wayland wl_shm" : "X11 XShm", W, H, gfps, pfps, (gfps * total_tris) / 1e6, inf.mhz, inf.therm_c);
            }
            if (is_wl) fv_wl_present_xrgb(win, xrgb, title[0] ? title : NULL);
            else       fv_x11_present_xrgb(win, xrgb, title[0] ? title : NULL);
        }
        double dt = _now_s() - t0;
        double gfps = (gns_sum > 0) ? ((double)done / ((double)gns_sum * 1e-9)) : 0.0;
        const char *pmode = use_pm ? (pm.turbo_gtt ? "turbo-xrgb8888" : "rgb565-2x2") : "bar1-rgba";
        printf("[VIEWER-WINDOW] backend=%s prime=%s %ux%u %u frames: %.1f FPS present, %.1f FPS GPU+Detile, %u MHz, %uC\n",
               is_wl ? "wayland-wl_shm" : "x11-xshm", pmode, W, H, done, (double)done / dt, gfps, inf.mhz, inf.therm_c);
        if (is_wl) fv_wl_close(win); else fv_x11_close(win);
        fermi_prime_fini(gpu, &pm); free(xrgb); free(raw);
    }
    fermi_boost(gpu, 0U);
    fermi_close(gpu);
    return 0;
}

/* c_bench_fermi.c - Native C Benchmark & Verification Linked Against -lfermi */
#include "fermi.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void _check(int cond, const char *msg) {
    if (!cond) { fprintf(stderr, "[FAIL] %s\n", msg); exit(1); }
}

int main(int argc, char **argv) {
    const char *sock = (argc > 1) ? argv[1] : "/tmp/fermi_g4_test.sock";
    const char *dist = (argc > 2) ? argv[2] : FERMI_DEFAULT_DIST_DIR;
    fermi_ctx_t *gpu = fermi_open(sock);
    _check(gpu != NULL, "fermi_open");
    fermi_info_t info;
    _check(fermi_info(gpu, &info) == 0, "fermi_info");
    _check(info.total_vram_bytes >= 464ULL * 1024ULL * 1024ULL, "total_vram >= 464 MiB");
    _check(fermi_boost(gpu, 1U) == 0, "fermi_boost(1)");

    /* 1. Zero-overhead native C SGEMM 2048x2048 (>= 135 GFLOPS!) + 1024x1024 verify */
    char kpath[512];
    snprintf(kpath, sizeof(kpath), "%s/sgemm128x128_sm21.bin", dist);
    uint32_t k_sg = 0;
    _check(fermi_load_kernel_file(gpu, kpath, &k_sg) == 0, "load sgemm128x128_sm21");

    const uint32_t Nv = 1024;
    size_t sz1 = (size_t)Nv * Nv * 4U;
    uint64_t vaA = fermi_alloc(gpu, sz1, 4096, 0);
    uint64_t vaB = fermi_alloc(gpu, sz1, 4096, 0);
    uint64_t vaC = fermi_alloc(gpu, sz1, 4096, 0);
    float *hA = (float *)malloc(sz1), *hB = (float *)malloc(sz1);
    for (uint32_t i = 0; i < Nv * Nv; i++) {
        hA[i] = ((i % 4U) == 0U) ? 1.0f : 0.25f;
        hB[i] = ((i % 2U) == 0U) ? 0.5f : -0.5f;
    }
    _check(fermi_write(gpu, vaA, hA, sz1) == 0, "write A 1024");
    _check(fermi_write(gpu, vaB, hB, sz1) == 0, "write B 1024");
    free(hA); free(hB);
    struct { uint64_t a, b, c; uint32_t n, pad; } cb1 = { vaA, vaB, vaC, Nv, 0 };
    uint64_t ns1 = 0;
    _check(fermi_launch(gpu, k_sg, Nv / 128, Nv / 128, 1, 16, 32, 1, 63, 37376, &cb1, sizeof(cb1), 0, &ns1) == 0, "SGEMM 1024");
    float out4[4];
    _check(fermi_read(gpu, vaC, out4, sizeof(out4)) == 0, "read C 1024");
    float exp = (float)(Nv / 4) * 0.5f + (float)(3 * Nv / 4) * 0.125f;
    _check(fabsf(out4[0] - exp) < 1e-2f && fabsf(out4[1] + exp) < 1e-2f, "SGEMM 1024 verify");
    fermi_free(gpu, vaA); fermi_free(gpu, vaB); fermi_free(gpu, vaC);

    const uint32_t N2 = 2048;
    size_t sz2 = (size_t)N2 * N2 * 4U;
    vaA = fermi_alloc(gpu, sz2, 4096, 0);
    vaB = fermi_alloc(gpu, sz2, 4096, 0);
    vaC = fermi_alloc(gpu, sz2, 4096, 0);
    struct { uint64_t a, b, c; uint32_t n, pad; } cb2 = { vaA, vaB, vaC, N2, 0 };
    uint64_t best = ~0ULL, tns = 0;
    for (int it = 0; it < 4; it++) {
        _check(fermi_launch(gpu, k_sg, N2 / 128, N2 / 128, 1, 16, 32, 1, 63, 37376, &cb2, sizeof(cb2), 0, &tns) == 0, "SGEMM 2048");
        if (it > 0 && tns < best) best = tns;
    }
    double gflops = (2.0 * (double)N2 * (double)N2 * (double)N2) / (double)best;
    _check(gflops >= 135.0, "C SGEMM 2048 >= 135 GFLOPS");
    printf("[PASS] C libfermi.so SGEMM 2048x2048: %.2f ms -> %.2f GFLOPS (>= 135!)\n", best / 1e6, gflops);

    /* 2. Upper VRAM DMA copy from C */
    uint64_t vaU = fermi_alloc(gpu, 1024 * 1024, 4096, 1);
    _check(vaU >= FERMI_VA_UPPER_HEAP, "alloc upper VRAM");
    uint32_t pat[256], got[256];
    for (uint32_t i = 0; i < 256; i++) pat[i] = 0x5A000000U ^ (i * 0x10101U);
    _check(fermi_write(gpu, vaU, pat, sizeof(pat)) == 0, "write upper VRAM via DMA");
    _check(fermi_read(gpu, vaU, got, sizeof(got)) == 0, "read upper VRAM via DMA");
    _check(memcmp(pat, got, sizeof(pat)) == 0, "upper VRAM DMA roundtrip");
    fermi_free(gpu, vaU); fermi_free(gpu, vaA); fermi_free(gpu, vaB); fermi_free(gpu, vaC);

    /* 3. Native C 0x9197 3D Hardware Render + M2MF Detile check! */
    fermi_3d_state_t st3d;
    _check(fermi_3d_init(gpu, &st3d, 320, 240, dist) == 0, "fermi_3d_init");
    uint8_t tex[32 * 32 * 4];
    memset(tex, 0xFF, sizeof(tex));
    uint32_t tslot = 0;
    _check(fermi_3d_upload_tex(gpu, &st3d, 32, 32, tex, 1, &tslot) == 0, "3d upload tex");
    float quad_v[4 * 16] = {
        -0.5f,-0.5f,0,1, 0,0,1,0, 0.2f,0.9f,0.3f,1, 0,0,0,0,
         0.5f,-0.5f,0,1, 0,0,1,0, 0.2f,0.9f,0.3f,1, 1,0,0,0,
         0.5f, 0.5f,0,1, 0,0,1,0, 0.2f,0.9f,0.3f,1, 1,1,0,0,
        -0.5f, 0.5f,0,1, 0,0,1,0, 0.2f,0.9f,0.3f,1, 0,1,0,0,
    };
    uint32_t quad_i[6] = { 0, 1, 2, 0, 2, 3 };
    fermi_3d_obj_t obj;
    memset(&obj, 0, sizeof(obj));
    obj.mesh.v_va = fermi_alloc(gpu, sizeof(quad_v), 256, 0);
    obj.mesh.i_va = fermi_alloc(gpu, sizeof(quad_i), 256, 0);
    obj.mesh.v_bytes = sizeof(quad_v); obj.mesh.i_bytes = sizeof(quad_i); obj.mesh.i_count = 6;
    _check(fermi_write(gpu, obj.mesh.v_va, quad_v, sizeof(quad_v)) == 0, "write vb");
    _check(fermi_write(gpu, obj.mesh.i_va, quad_i, sizeof(quad_i)) == 0, "write ib");
    for (int d = 0; d < 16; d += 5) { obj.mvp[d] = 1.0f; obj.model[d] = 1.0f; }
    obj.ambient = 1.0f; obj.alpha = 1.0f; obj.tex_slot = tslot; obj.flags = 4 | 8;
    float light[3] = { 0, 0, 1 }, cam[3] = { 0, 0, 2 }, clr[4] = { 0, 0, 0, 1 };
    uint64_t rns = 0;
    _check(fermi_3d_render(gpu, &st3d, &obj, 1, light, cam, clr, 1, &rns) == 0, "3d render");
    uint8_t *fb = (uint8_t *)malloc(320 * 240 * 4);
    _check(fermi_3d_read_rgba(gpu, &st3d, fb) == 0, "3d read rgba");
    uint8_t *mid = fb + (120 * 320 + 160) * 4;
    _check(mid[1] > 200 && mid[0] < 80, "C 3D center pixel green");
    printf("[PASS] C libfermi.so 0x9197 3D ZETA+TEX+Detile: %.2f ms, center=(%u,%u,%u)\n",
           rns / 1e6, mid[0], mid[1], mid[2]);
    free(fb);
    fermi_close(gpu);
    return 0;
}

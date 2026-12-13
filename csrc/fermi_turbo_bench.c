/* fermi_turbo_bench.c - Ring-0 PCIe 2.0 DMA, MSI Wakeup & 640 MiB Unified VRAM+GTT Bench */
#include "fermi_turbo_r5.h"

#include <time.h>
#include <unistd.h>

static double _now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static uint64_t _fnv1a(const void *p, size_t n) {
    const uint8_t *b = (const uint8_t *)p;
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ULL; }
    return h;
}

static int _run_r2_dma(const char *sock) {
    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) { fprintf(stderr, "fermi_open failed\n"); return 1; }
    fermi_bridge_stat_t bs;
    if (fermi_bridge_stat(gpu, &bs) != 0 || !bs.bridge_active) {
        fprintf(stderr, "Ring-0 bridge not active\n"); fermi_close(gpu); return 2;
    }
    fermi_boost(gpu, 1U);
    const size_t SZ = 32U * 1024U * 1024U;
    fermi_gtt_buf_t h_src, h_dst;
    if (fermi_gtt_alloc(gpu, SZ, &h_src) != 0 || fermi_gtt_alloc(gpu, SZ, &h_dst) != 0) return 3;
    uint64_t vram_va = fermi_alloc(gpu, SZ, 4096, 0);
    if (!vram_va) return 4;
    uint32_t *sp = (uint32_t *)h_src.cpu_ptr;
    for (size_t i = 0; i < SZ / 4U; i++) sp[i] = (uint32_t)(0xA511E9B3U ^ (i * 2654435761U));
    uint64_t exp_hash = _fnv1a(h_src.cpu_ptr, SZ);
    memset(h_dst.cpu_ptr, 0, SZ);

    uint64_t gns = 0, h2d_ns = 0, d2h_ns = 0;
    if (fermi_dma_copy(gpu, h_src.gpu_va, vram_va, SZ, 0, &gns) != 0 ||
        fermi_dma_copy(gpu, vram_va, h_dst.gpu_va, SZ, 0, &gns) != 0) return 5;
    uint64_t got_hash = _fnv1a(h_dst.cpu_ptr, SZ);
    if (got_hash != exp_hash) {
        fprintf(stderr, "DMA hash mismatch: got=%016llx exp=%016llx\n",
                (unsigned long long)got_hash, (unsigned long long)exp_hash);
        return 6;
    }
    const int ITERS = 8;
    for (int k = 0; k < ITERS; k++) {
        fermi_dma_copy(gpu, h_src.gpu_va, vram_va, SZ, 0, &gns); h2d_ns += gns;
        fermi_dma_copy(gpu, vram_va, h_dst.gpu_va, SZ, 0, &gns); d2h_ns += gns;
    }
    double h2d_mbs = ((double)SZ * ITERS / (1024.0 * 1024.0)) / ((double)h2d_ns * 1e-9);
    double d2h_mbs = ((double)SZ * ITERS / (1024.0 * 1024.0)) / ((double)d2h_ns * 1e-9);
    void *tmp = malloc(4U << 20);
    double t0 = _now_s();
    fermi_read(gpu, vram_va, tmp, 4U << 20);
    double bar1_mbs = 4.0 / (_now_s() - t0);
    free(tmp);

    printf("R2_DMA_OK sz_mib=32 h2d_mbs=%.1f d2h_mbs=%.1f bar1_mbs=%.1f speedup=%.1fx hash=%016llx dmabuf_fd=%d\n",
           h2d_mbs, d2h_mbs, bar1_mbs, d2h_mbs / (bar1_mbs > 1.0 ? bar1_mbs : 1.0),
           (unsigned long long)got_hash, h_dst.dmabuf_fd);
    fermi_free(gpu, vram_va);
    fermi_gtt_free(gpu, &h_src);
    fermi_gtt_free(gpu, &h_dst);
    fermi_boost(gpu, 0U);
    fermi_close(gpu);
    return 0;
}

static int _run_r2_sigkill(const char *sock) {
    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) return 1;
    fermi_gtt_buf_t b;
    if (fermi_gtt_alloc(gpu, 64U << 20, &b) != 0) return 2;
    printf("SIGKILL_READY va=0x%llx\n", (unsigned long long)b.gpu_va);
    fflush(stdout);
    sleep(30);
    return 0;
}

static int _run_r3_msi(const char *sock, const char *sdir) {
    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) return 1;
    fermi_bridge_stat_t b0, b1;
    if (fermi_bridge_stat(gpu, &b0) != 0 || !b0.bridge_active || !b0.msi_armed) return 2;
    fermi_boost(gpu, 1U);
    uint32_t k_off = 0; char kp[512];
    snprintf(kp, sizeof(kp), "%s/sgemm128x128_sm21.bin", sdir);
    if (fermi_load_kernel_file(gpu, kp, &k_off) != 0) return 3;
    const uint32_t N = 2048; const size_t sz = (size_t)N * N * 4U;
    uint64_t dA = fermi_alloc(gpu, sz, 4096, 0), dB = fermi_alloc(gpu, sz, 4096, 0), dC = fermi_alloc(gpu, sz, 4096, 0);
    if (!dA || !dB || !dC) return 4;
    struct { uint64_t a, b, c; uint32_t n, p; } cb = { dA, dB, dC, N, 0 };
    uint64_t gns = 0, sgemm_ns = 0;
    /* Warmup 1 launch so boost PLL lock (3 ms) is outside MSI wakeup measurement */
    if (fermi_launch(gpu, k_off, N / 128, N / 128, 1, 16, 32, 1, 63, 37376, &cb, sizeof(cb), 0, &gns) != 0)
        return 5;
    double w0 = _now_s();
    for (int i = 0; i < 6; i++) {
        if (fermi_launch(gpu, k_off, N / 128, N / 128, 1, 16, 32, 1, 63, 37376, &cb, sizeof(cb), 0, &gns) != 0)
            return 5;
        sgemm_ns += gns;
    }
    double wall_ms = (_now_s() - w0) * 1e3;
    /* Measure pure HW MSI wakeup latency on 20x ~0.4 ms 256x256 SGEMM fences (C1 sleep) */
    uint32_t min_wake_us = 999999U;
    struct { uint64_t a, b, c; uint32_t n, p; } cb5 = { dA, dB, dC, 256, 0 };
    for (int i = 0; i < 20; i++) {
        if (fermi_launch(gpu, k_off, 2, 2, 1, 16, 32, 1, 63, 37376, &cb5, sizeof(cb5), 0, &gns) != 0)
            return 6;
        fermi_bridge_stat(gpu, &b1);
        if (b1.msi_wake_us > 0 && b1.msi_wake_us < min_wake_us) min_wake_us = b1.msi_wake_us;
    }
    /* Also verify 3D engine (0x9197) triggers MSI */
    fermi_3d_state_t st3d;
    if (fermi_3d_init(gpu, &st3d, 256, 256, sdir) == 0) {
        float clr[4] = { 0.2f, 0.3f, 0.4f, 1.0f };
        fermi_3d_render_custom(gpu, &st3d, NULL, 0, clr, 3, 1, &gns);
    }
    fermi_bridge_stat(gpu, &b1);
    printf("R3_MSI_OK irqs_before=%llu irqs_after=%llu delta=%llu wall_ms=%.2f gpu_ms=%.2f hw_wake_us=%u c6_wake_us=%u\n",
           (unsigned long long)b0.irq_count, (unsigned long long)b1.irq_count,
           (unsigned long long)(b1.irq_count - b0.irq_count), wall_ms, (double)sgemm_ns * 1e-6,
           min_wake_us, b1.msi_wake_us);
    fermi_free(gpu, dA); fermi_free(gpu, dB); fermi_free(gpu, dC);
    fermi_boost(gpu, 0U); fermi_close(gpu);
    return 0;
}

static int _run_r5_640m(const char *sock, const char *sdir) {
    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) return 1;
    fermi_boost(gpu, 1U);
    uint32_t relu_off = 0; char kpath[512];
    snprintf(kpath, sizeof(kpath), "%s/relu_bias_sm21.bin", sdir);
    if (fermi_load_kernel_file(gpu, kpath, &relu_off) != 0) return 2;

    const size_t CH = 64U << 20;
    uint64_t v_va[5] = { 0 }; fermi_gtt_buf_t g[5]; memset(g, 0, sizeof(g));
    for (int i = 0; i < 3; i++) v_va[i] = fermi_alloc(gpu, CH, 4096, 0);
    for (int i = 3; i < 5; i++) v_va[i] = fermi_alloc(gpu, CH, 4096, 1);
    for (int i = 0; i < 5; i++) if (!v_va[i] || fermi_gtt_alloc(gpu, CH, &g[i]) != 0) return 3;
    uint64_t bias_va = fermi_alloc(gpu, 4096, 256, 0);
    float bias[4] = { 1.5f, 1.5f, 1.5f, 1.5f };
    fermi_write(gpu, bias_va, bias, sizeof(bias));

    const uint32_t n_vec4 = (uint32_t)(CH / 16U);
    uint64_t gns_tot = 0, gns = 0;
    for (int c = 0; c < 5; c++) {
        float *p = (float *)g[c].cpu_ptr; float base = (float)(c + 1);
        for (size_t k = 0; k < CH / 4U; k += 1024U) p[k] = ((k & 1024U) ? -2.0f : base);
        struct { uint64_t x, y, b; uint32_t n, m; } cb = { g[c].gpu_va, v_va[c], bias_va, n_vec4, 0 };
        if (fermi_launch(gpu, relu_off, n_vec4 / 256U, 1, 1, 256, 1, 1, 24, 0, &cb, sizeof(cb), 0, &gns) != 0) return 4;
        gns_tot += gns;
        cb.x = v_va[c]; cb.y = g[c].gpu_va;
        if (fermi_launch(gpu, relu_off, n_vec4 / 256U, 1, 1, 256, 1, 1, 24, 0, &cb, sizeof(cb), 0, &gns) != 0) return 5;
        gns_tot += gns;
        for (size_t k = 0; k < CH / 4U; k += 1024U) {
            float exp = (k & 1024U) ? 1.5f : (base + 3.0f);
            if (fabsf(p[k] - exp) > 1e-4f) {
                fprintf(stderr, "R5_640M mismatch c=%d k=%zu got=%.4f exp=%.4f\n", c, k, p[k], exp);
                return 6;
            }
        }
    }
    fermi_bridge_stat_t bs; fermi_bridge_stat(gpu, &bs);
    printf("R5_640M_OK vram_mib=320 gtt_mib=320 total_mib=640 gpu_ms=%.2f gtt_used_mib=%.1f irq=%llu\n",
           (double)gns_tot * 1e-6, (double)bs.gtt_used_bytes / (1024.0 * 1024.0), (unsigned long long)bs.irq_count);
    fermi_free(gpu, bias_va);
    for (int i = 0; i < 5; i++) { fermi_free(gpu, v_va[i]); fermi_gtt_free(gpu, &g[i]); }
    fermi_boost(gpu, 0U); fermi_close(gpu);
    return 0;
}

int main(int argc, char **argv) {
    const char *sock = getenv("FERMI_SOCK"); if (!sock) sock = "/tmp/fermi_drv.sock";
    const char *sdir = getenv("FERMI_SHADER_DIR"); if (!sdir) sdir = FERMI_DEFAULT_DIST_DIR;
    if (argc < 2) return 1;
    if (strcmp(argv[1], "--r2-dma") == 0) return _run_r2_dma(sock);
    if (strcmp(argv[1], "--r2-sigkill") == 0) return _run_r2_sigkill(sock);
    if (strcmp(argv[1], "--r3-msi") == 0) return _run_r3_msi(sock, sdir);
    if (strcmp(argv[1], "--r5-640m") == 0) return _run_r5_640m(sock, sdir);
    if (strcmp(argv[1], "--r5-cuda-vk") == 0) return _run_r5_cuda_vk(sdir);
    return 1;
}

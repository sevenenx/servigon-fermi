/* libfermi_vram.c - Daemon-Isolated Multi-Client 480 MiB VRAM & Hardware 0x9039 DMA */
#include "libfermi_internal.h"

#include <errno.h>
#include <string.h>

uint64_t fermi_alloc(fermi_ctx_t *ctx, size_t size, size_t align, int prefer_upper) {
    if (!ctx || size == 0 || size > 0x10000000ULL) return 0;
    uint32_t a[10] = {
        (uint32_t)size, (uint32_t)(align < 256U ? 256U : align),
        prefer_upper ? 1U : 0U
    };
    fipc_rep_t rep;
    if (fermi_rpc(ctx, FIPC_OP_ALLOC, a, NULL, 0, &rep) != 0) return 0;
    return rep.q0;
}

int fermi_free(fermi_ctx_t *ctx, uint64_t gpu_va) {
    if (!ctx || !gpu_va) return -EINVAL;
    uint32_t a[10] = { (uint32_t)gpu_va, (uint32_t)(gpu_va >> 32) };
    return fermi_rpc(ctx, FIPC_OP_FREE, a, NULL, 0, NULL);
}

int fermi_dma_copy(fermi_ctx_t *ctx, uint64_t src_va, uint64_t dst_va,
                   size_t size, int async_flag, uint64_t *gpu_ns) {
    uint64_t tot = 0;
    size_t pos = 0;
    while (pos < size) {
        size_t chunk = size - pos;
        if (chunk > (64U * 1024U * 1024U)) chunk = (64U * 1024U * 1024U);
        uint64_t s = src_va + pos, d = dst_va + pos;
        uint32_t a[10] = {
            (uint32_t)s, (uint32_t)d, (uint32_t)chunk, 1U,
            (uint32_t)(s >> 32), (uint32_t)(d >> 32)
        };
        fipc_rep_t rep;
        int rc = fermi_rpc(ctx, async_flag ? FIPC_OP_DMA_ASYNC : FIPC_OP_DMA_CPY,
                           a, NULL, 0, &rep);
        if (rc != 0) return rc;
        tot += rep.q0;
        pos += chunk;
    }
    if (gpu_ns) *gpu_ns = tot;
    return 0;
}

static int _write_bar1(fermi_ctx_t *ctx, uint64_t off, const void *src, size_t size) {
    uint32_t a[10] = { (uint32_t)off, (uint32_t)size };
    return fermi_rpc(ctx, FIPC_OP_WR_VRAM, a, src, size, NULL);
}

static int _read_bar1(fermi_ctx_t *ctx, uint64_t off, void *dst, size_t size) {
    fipc_req_t req;
    memset(&req, 0, sizeof(req));
    req.magic = FIPC_MAGIC;
    req.op = FIPC_OP_RD_VRAM;
    req.a[0] = (uint32_t)off;
    req.a[1] = (uint32_t)size;
    int rc = fermi_sock_write(ctx->fd, &req, sizeof(req));
    if (rc != 0) return rc;
    fipc_rep_t rep;
    rc = fermi_sock_read(ctx->fd, &rep, sizeof(rep));
    if (rc != 0) return rc;
    if (rep.status != 0) return rep.status;
    return fermi_sock_read(ctx->fd, dst, size);
}

static int _ensure_stage(fermi_ctx_t *ctx) {
    if (ctx->stage_va) return 0;
    ctx->stage_va = fermi_alloc(ctx, FERMI_STAGE_BYTES, 65536, 0);
    return ctx->stage_va ? 0 : -ENOMEM;
}

int fermi_write(fermi_ctx_t *ctx, uint64_t gpu_va, const void *src, size_t size) {
    if (gpu_va >= FERMI_VA_BAR1_HEAP && gpu_va + size <= FERMI_VA_BAR1_HEAP + FERMI_BAR1_BYTES)
        return _write_bar1(ctx, gpu_va - FERMI_VA_BAR1_HEAP, src, size);
    int rc = _ensure_stage(ctx);
    if (rc != 0) return rc;
    const uint8_t *p = (const uint8_t *)src;
    size_t pos = 0;
    while (pos < size) {
        size_t chunk = size - pos;
        if (chunk > FERMI_STAGE_BYTES) chunk = FERMI_STAGE_BYTES;
        if (chunk > 65536U && (chunk & 4095U)) chunk &= ~4095ULL;
        rc = _write_bar1(ctx, ctx->stage_va - FERMI_VA_BAR1_HEAP, p + pos, chunk);
        if (rc != 0) return rc;
        rc = fermi_dma_copy(ctx, ctx->stage_va, gpu_va + pos, chunk, 0, NULL);
        if (rc != 0) return rc;
        pos += chunk;
    }
    return 0;
}

int fermi_read(fermi_ctx_t *ctx, uint64_t gpu_va, void *dst, size_t size) {
    if (gpu_va >= FERMI_VA_BAR1_HEAP && gpu_va + size <= FERMI_VA_BAR1_HEAP + FERMI_BAR1_BYTES)
        return _read_bar1(ctx, gpu_va - FERMI_VA_BAR1_HEAP, dst, size);
    int rc = _ensure_stage(ctx);
    if (rc != 0) return rc;
    uint8_t *p = (uint8_t *)dst;
    size_t pos = 0;
    while (pos < size) {
        size_t chunk = size - pos;
        if (chunk > FERMI_STAGE_BYTES) chunk = FERMI_STAGE_BYTES;
        if (chunk > 65536U && (chunk & 4095U)) chunk &= ~4095ULL;
        rc = fermi_dma_copy(ctx, gpu_va + pos, ctx->stage_va, chunk, 0, NULL);
        if (rc != 0) return rc;
        rc = _read_bar1(ctx, ctx->stage_va - FERMI_VA_BAR1_HEAP, p + pos, chunk);
        if (rc != 0) return rc;
        pos += chunk;
    }
    return 0;
}

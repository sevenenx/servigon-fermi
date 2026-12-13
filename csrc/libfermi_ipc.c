/* libfermi_ipc.c - Zero-overhead AF_UNIX IPC, Compute & Raw Pushbuffer Client */
#include "libfermi_internal.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

int fermi_sock_write(int fd, const void *buf, size_t n) {
    const uint8_t *p = (const uint8_t *)buf;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (w == 0) return -EPIPE;
        p += (size_t)w;
        n -= (size_t)w;
    }
    return 0;
}

int fermi_sock_read(int fd, void *buf, size_t n) {
    uint8_t *p = (uint8_t *)buf;
    while (n > 0) {
        ssize_t r = read(fd, p, n);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (r == 0) return -ECONNRESET;
        p += (size_t)r;
        n -= (size_t)r;
    }
    return 0;
}

int fermi_rpc(fermi_ctx_t *ctx, uint32_t op, const uint32_t args[10],
              const void *payload, size_t plen, fipc_rep_t *rep) {
    fipc_req_t req;
    memset(&req, 0, sizeof(req));
    req.magic = FIPC_MAGIC;
    req.op = op;
    if (args) memcpy(req.a, args, sizeof(req.a));
    int rc = fermi_sock_write(ctx->fd, &req, sizeof(req));
    if (rc != 0) return rc;
    if (payload && plen > 0) {
        rc = fermi_sock_write(ctx->fd, payload, plen);
        if (rc != 0) return rc;
    }
    fipc_rep_t tmp;
    fipc_rep_t *dst = rep ? rep : &tmp;
    rc = fermi_sock_read(ctx->fd, dst, sizeof(*dst));
    if (rc != 0) return rc;
    return dst->status;
}

fermi_ctx_t *fermi_open(const char *sock_path) {
    if (!sock_path) sock_path = "/tmp/fermi_drv.sock";
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return NULL;
    struct sockaddr_un sa;
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    strncpy(sa.sun_path, sock_path, sizeof(sa.sun_path) - 1);
    if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        close(fd);
        return NULL;
    }
    fermi_ctx_t *ctx = (fermi_ctx_t *)calloc(1, sizeof(*ctx));
    if (!ctx) { close(fd); return NULL; }
    ctx->fd = fd;
    return ctx;
}

void fermi_close(fermi_ctx_t *ctx) {
    if (!ctx) return;
    if (ctx->stage_va) fermi_free(ctx, ctx->stage_va);
    if (ctx->fd >= 0) close(ctx->fd);
    free(ctx);
}

int fermi_info(fermi_ctx_t *ctx, fermi_info_t *out) {
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_INFO, NULL, NULL, 0, &rep);
    if (rc != 0) return rc;
    if (out) {
        out->therm_c = rep.therm_c;
        out->mhz = rep.mhz;
        out->boost = rep.aux;
        out->heap_va = rep.q0;
        out->heap_bytes = rep.q1;
        out->total_vram_bytes = FERMI_TOTAL_VRAM;
    }
    return 0;
}

int fermi_stats(fermi_ctx_t *ctx, fermi_stats_t *out) {
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_STATS, NULL, NULL, 0, &rep);
    if (rc != 0) return rc;
    if (out) {
        out->therm_c = rep.therm_c;
        out->mhz = rep.mhz;
        out->dmas = rep.aux;
        out->launches = rep.q0;
        out->gpu_ns = rep.q1;
    }
    return 0;
}

int fermi_mem_info(fermi_ctx_t *ctx, fermi_mem_info_t *out) {
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_MEM_INFO, NULL, NULL, 0, &rep);
    if (rc != 0) return rc;
    if (out) {
        out->therm_c = rep.therm_c;
        out->mhz = rep.mhz;
        out->active_clients = (rep.aux >> 16) & 0xFFFFU;
        out->pm_auto = (rep.aux >> 8) & 0xFFU;
        out->boost_active = rep.aux & 0xFFU;
        out->used_vram_bytes = rep.q0;
        out->total_vram_bytes = rep.q1;
    }
    return 0;
}

int fermi_boost(fermi_ctx_t *ctx, uint32_t mode) {
    uint32_t a[10] = { mode };
    return fermi_rpc(ctx, FIPC_OP_BOOST, a, NULL, 0, NULL);
}

int fermi_shutdown(fermi_ctx_t *ctx) {
    return fermi_rpc(ctx, FIPC_OP_SHUTDN, NULL, NULL, 0, NULL);
}

int fermi_load_code(fermi_ctx_t *ctx, const void *sass, size_t bytes, uint32_t *code_off) {
    if (!ctx || !sass || bytes == 0 || bytes > 0x40000U) return -EINVAL;
    uint32_t a[10] = { (uint32_t)bytes };
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_CODE_ALLOC, a, sass, bytes, &rep);
    if (rc != 0) return rc;
    if (code_off) *code_off = rep.aux;
    return 0;
}

int fermi_load_kernel_file(fermi_ctx_t *ctx, const char *path, uint32_t *code_off) {
    FILE *f = fopen(path, "rb");
    if (!f) return -errno;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 0x40000L) { fclose(f); return -EINVAL; }
    void *buf = malloc((size_t)sz);
    if (!buf) { fclose(f); return -ENOMEM; }
    size_t nr = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    int rc = (nr == (size_t)sz) ? fermi_load_code(ctx, buf, (size_t)sz, code_off) : -EIO;
    free(buf);
    return rc;
}

int fermi_launch(fermi_ctx_t *ctx, uint32_t code_off,
                 uint32_t gx, uint32_t gy, uint32_t gz,
                 uint32_t bx, uint32_t by, uint32_t bz,
                 uint32_t gpr, uint32_t shared,
                 const void *cb0, size_t cb0_bytes,
                 int async_flag, uint64_t *gpu_ns) {
    if ((cb0_bytes & 3U) != 0 || cb0_bytes > 256U) return -EINVAL;
    uint32_t a[10] = { code_off, gx, gy, gz, bx, by, bz, gpr, shared, (uint32_t)(cb0_bytes >> 2) };
    fipc_rep_t rep;
    uint32_t op = async_flag ? FIPC_OP_LAUNCH_ASYNC : FIPC_OP_LAUNCH;
    int rc = fermi_rpc(ctx, op, a, cb0, cb0_bytes, &rep);
    if (rc == 0 && gpu_ns) *gpu_ns = rep.q0;
    return rc;
}

int fermi_sync(fermi_ctx_t *ctx, uint64_t *gpu_ns, uint32_t *batch_ops) {
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_SYNC, NULL, NULL, 0, &rep);
    if (rc == 0) {
        if (gpu_ns) *gpu_ns = rep.q0;
        if (batch_ops) *batch_ops = rep.aux;
    }
    return rc;
}

int fermi_push_raw(fermi_ctx_t *ctx, const uint32_t *dwords, uint32_t count, uint64_t *gpu_ns) {
    if (count == 0 || count > 3800U) return -EINVAL;
    uint32_t a[10] = { count };
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_PUSH_RAW, a, dwords, (size_t)count * 4U, &rep);
    if (rc == 0 && gpu_ns) *gpu_ns = rep.q0;
    return rc;
}

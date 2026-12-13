/* libfermi_gtt.c - Ring-0 PCIe GTT Allocator, SCM_RIGHTS dma-buf & MSI Telemetry */
#include "libfermi_internal.h"

#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>

int fermi_bridge_stat(fermi_ctx_t *ctx, fermi_bridge_stat_t *out) {
    if (!ctx || !out) return -EINVAL;
    memset(out, 0, sizeof(*out));
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_BRIDGE_INFO, NULL, NULL, 0, &rep);
    if (rc != 0) return rc;
    out->bridge_active = rep.aux & 1U;
    out->msi_armed = (rep.aux >> 1) & 1U;
    out->msi_wake_us = rep.aux >> 8;
    out->gtt_used_bytes = rep.q0;
    out->gtt_total_bytes = out->bridge_active ? FERMI_GTT_BYTES : 0ULL;
    out->irq_count = rep.q1;
    return 0;
}

int fermi_gtt_alloc(fermi_ctx_t *ctx, size_t bytes, fermi_gtt_buf_t *out) {
    if (!ctx || !out || bytes == 0 || bytes > (128ULL << 20)) return -EINVAL;
    memset(out, 0, sizeof(*out));
    out->dmabuf_fd = -1;

    fipc_req_t req;
    memset(&req, 0, sizeof(req));
    req.magic = FIPC_MAGIC;
    req.op = FIPC_OP_GTT_ALLOC;
    req.a[0] = (uint32_t)bytes;
    int rc = fermi_sock_write(ctx->fd, &req, sizeof(req));
    if (rc != 0) return rc;

    fipc_rep_t rep;
    memset(&rep, 0, sizeof(rep));
    uint8_t cbuf[CMSG_SPACE(sizeof(int))];
    memset(cbuf, 0, sizeof(cbuf));
    size_t got = 0;
    int got_fd = -1;
    while (got < sizeof(rep)) {
        struct iovec iov = { (uint8_t *)&rep + got, sizeof(rep) - got };
        struct msghdr msg;
        memset(&msg, 0, sizeof(msg));
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
        msg.msg_control = cbuf;
        msg.msg_controllen = sizeof(cbuf);
        ssize_t n = recvmsg(ctx->fd, &msg, MSG_CMSG_CLOEXEC);
        if (n < 0) {
            if (errno == EINTR) continue;
            if (got_fd >= 0) close(got_fd);
            return -errno;
        }
        if (n == 0) {
            if (got_fd >= 0) close(got_fd);
            return -ECONNRESET;
        }
        for (struct cmsghdr *c = CMSG_FIRSTHDR(&msg); c; c = CMSG_NXTHDR(&msg, c)) {
            if (c->cmsg_level == SOL_SOCKET && c->cmsg_type == SCM_RIGHTS &&
                c->cmsg_len >= CMSG_LEN(sizeof(int))) {
                int fd_tmp = -1;
                memcpy(&fd_tmp, CMSG_DATA(c), sizeof(int));
                if (got_fd < 0) got_fd = fd_tmp;
                else close(fd_tmp);
            }
        }
        got += (size_t)n;
    }

    if (rep.status != 0) {
        if (got_fd >= 0) close(got_fd);
        return rep.status;
    }
    if (got_fd < 0) return -EPROTO;

    void *ptr = mmap(NULL, (size_t)rep.q1, PROT_READ | PROT_WRITE, MAP_SHARED, got_fd, 0);
    if (ptr == MAP_FAILED) {
        int err = -errno;
        close(got_fd);
        uint32_t fa[10] = { (uint32_t)rep.q0, (uint32_t)(rep.q0 >> 32) };
        fermi_rpc(ctx, FIPC_OP_GTT_FREE, fa, NULL, 0, NULL);
        return err;
    }
    out->gpu_va = rep.q0;
    out->size = rep.q1;
    out->handle = rep.aux;
    out->dmabuf_fd = got_fd;
    out->cpu_ptr = ptr;
    return 0;
}

int fermi_gtt_free(fermi_ctx_t *ctx, fermi_gtt_buf_t *buf) {
    if (!buf) return 0;
    if (buf->cpu_ptr && buf->size > 0) munmap(buf->cpu_ptr, (size_t)buf->size);
    if (buf->dmabuf_fd >= 0) close(buf->dmabuf_fd);
    int rc = 0;
    if (ctx && buf->gpu_va >= FERMI_VA_GTT_BASE) {
        uint32_t a[10] = { (uint32_t)buf->gpu_va, (uint32_t)(buf->gpu_va >> 32) };
        rc = fermi_rpc(ctx, FIPC_OP_GTT_FREE, a, NULL, 0, NULL);
    }
    memset(buf, 0, sizeof(*buf));
    buf->dmabuf_fd = -1;
    return rc;
}

/* libfermi_internal.h - Internal Multi-Client IPC State for libfermi.so */
#ifndef LIBFERMI_INTERNAL_H
#define LIBFERMI_INTERNAL_H

#include "fermi.h"

#define FIPC_MAGIC           0x46524D31U
#define FIPC_OP_INFO         1U
#define FIPC_OP_WR_VRAM      2U
#define FIPC_OP_RD_VRAM      3U
#define FIPC_OP_UP_CODE      4U
#define FIPC_OP_DMA_CPY      5U
#define FIPC_OP_LAUNCH       6U
#define FIPC_OP_BOOST        7U
#define FIPC_OP_LAUNCH_ASYNC 8U
#define FIPC_OP_DMA_ASYNC    9U
#define FIPC_OP_SYNC         10U
#define FIPC_OP_STATS        11U
#define FIPC_OP_PUSH_RAW     12U
#define FIPC_OP_ALLOC        13U
#define FIPC_OP_FREE         14U
#define FIPC_OP_CODE_ALLOC   15U
#define FIPC_OP_MEM_INFO     16U
#define FIPC_OP_DISP_RD      17U
#define FIPC_OP_DISP_WR      18U
#define FIPC_OP_DISP_AUX     19U
#define FIPC_OP_GTT_ALLOC    20U
#define FIPC_OP_GTT_FREE     21U
#define FIPC_OP_BRIDGE_INFO  22U
#define FIPC_OP_SHUTDN       99U

#define FERMI_STAGE_BYTES    (4U * 1024U * 1024U)

typedef struct {
    uint32_t magic;
    uint32_t op;
    uint32_t a[10];
    uint8_t  pad[16];
} __attribute__((packed)) fipc_req_t;

typedef struct {
    int32_t  status;
    uint32_t therm_c;
    uint32_t mhz;
    uint32_t aux;
    uint64_t q0;
    uint64_t q1;
} __attribute__((packed)) fipc_rep_t;

struct fermi_ctx {
    int      fd;
    uint64_t stage_va; /* lazily allocated only on Upper VRAM host transfer */
};

int fermi_sock_write(int fd, const void *buf, size_t n);
int fermi_sock_read(int fd, void *buf, size_t n);
int fermi_rpc(fermi_ctx_t *ctx, uint32_t op, const uint32_t args[10],
              const void *payload, size_t plen, fipc_rep_t *rep);

#endif

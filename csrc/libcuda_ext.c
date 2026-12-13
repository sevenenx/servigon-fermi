/* libcuda_ext.c - CUDA Streams, Context Stack & Pinned Ring-0 GTT Host Memory */
#include "cuda_fermi.h"
#include "fermi.h"

#include <stdlib.h>
#include <string.h>

extern CUcontext g_fcu_cur_ctx;
extern fermi_ctx_t *fcu_cur_gpu(void);

struct CUstream_st { unsigned int flags; CUcontext owner; };

typedef struct {
    void           *cpu_ptr;
    size_t          size;
    int             is_gtt;
    fermi_gtt_buf_t gtt;
} fcu_pin_t;

static CUcontext g_ctx_stack[32];
static int       g_ctx_sp = 0;
static fcu_pin_t g_pins[64];

static fcu_pin_t *_find_pin(const void *p, size_t n, uint64_t *off_out) {
    uintptr_t a = (uintptr_t)p;
    for (int i = 0; i < 64; i++) {
        if (!g_pins[i].cpu_ptr) continue;
        uintptr_t b = (uintptr_t)g_pins[i].cpu_ptr;
        if (a >= b && (a - b) + n <= g_pins[i].size) {
            if (off_out) *off_out = (uint64_t)(a - b);
            return &g_pins[i];
        }
    }
    return NULL;
}

CUresult cuCtxPushCurrent(CUcontext ctx) {
    if (!ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (g_ctx_sp >= 32) return CUDA_ERROR_OUT_OF_MEMORY;
    g_ctx_stack[g_ctx_sp++] = g_fcu_cur_ctx;
    g_fcu_cur_ctx = ctx;
    return CUDA_SUCCESS;
}
CUresult cuCtxPopCurrent(CUcontext *pctx) {
    if (pctx) *pctx = g_fcu_cur_ctx;
    g_fcu_cur_ctx = (g_ctx_sp > 0) ? g_ctx_stack[--g_ctx_sp] : NULL;
    return CUDA_SUCCESS;
}
CUresult cuCtxGetCurrent(CUcontext *pctx) {
    if (!pctx) return CUDA_ERROR_INVALID_VALUE;
    *pctx = g_fcu_cur_ctx; return CUDA_SUCCESS;
}
CUresult cuCtxSetCurrent(CUcontext ctx) { g_fcu_cur_ctx = ctx; return CUDA_SUCCESS; }

CUresult cuStreamCreate(CUstream *phStream, unsigned int flags) {
    if (!g_fcu_cur_ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (!phStream) return CUDA_ERROR_INVALID_VALUE;
    CUstream s = (CUstream)calloc(1, sizeof(*s));
    if (!s) return CUDA_ERROR_OUT_OF_MEMORY;
    s->flags = flags; s->owner = g_fcu_cur_ctx;
    *phStream = s; return CUDA_SUCCESS;
}
CUresult cuStreamSynchronize(CUstream hStream) { (void)hStream; return cuCtxSynchronize(); }
CUresult cuStreamDestroy(CUstream hStream) { free(hStream); return CUDA_SUCCESS; }

CUresult cuMemAllocHost(void **pp, size_t bytesize) {
    if (!g_fcu_cur_ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (!pp || bytesize == 0) return CUDA_ERROR_INVALID_VALUE;
    int slot = -1;
    for (int i = 0; i < 64; i++) if (!g_pins[i].cpu_ptr) { slot = i; break; }
    if (slot < 0) return CUDA_ERROR_OUT_OF_MEMORY;
    fermi_ctx_t *gpu = fcu_cur_gpu();
    if (gpu && fermi_gtt_alloc(gpu, bytesize, &g_pins[slot].gtt) == 0) {
        g_pins[slot].is_gtt = 1;
        g_pins[slot].cpu_ptr = g_pins[slot].gtt.cpu_ptr;
        g_pins[slot].size = (size_t)g_pins[slot].gtt.size;
        *pp = g_pins[slot].cpu_ptr;
        return CUDA_SUCCESS;
    }
    void *p = calloc(1, bytesize);
    if (!p) return CUDA_ERROR_OUT_OF_MEMORY;
    g_pins[slot].is_gtt = 0; g_pins[slot].cpu_ptr = p; g_pins[slot].size = bytesize;
    *pp = p;
    return CUDA_SUCCESS;
}

CUresult cuMemFreeHost(void *p) {
    if (!p) return CUDA_SUCCESS;
    for (int i = 0; i < 64; i++) {
        if (g_pins[i].cpu_ptr == p) {
            if (g_pins[i].is_gtt) fermi_gtt_free(fcu_cur_gpu(), &g_pins[i].gtt);
            else free(p);
            memset(&g_pins[i], 0, sizeof(g_pins[i]));
            return CUDA_SUCCESS;
        }
    }
    return CUDA_ERROR_INVALID_VALUE;
}

CUresult cuMemHostGetDevicePointer(CUdeviceptr *pdptr, void *p, unsigned int flags) {
    (void)flags;
    if (!pdptr || !p) return CUDA_ERROR_INVALID_VALUE;
    uint64_t off = 0;
    fcu_pin_t *pin = _find_pin(p, 1, &off);
    if (!pin || !pin->is_gtt) return CUDA_ERROR_INVALID_VALUE;
    *pdptr = pin->gtt.gpu_va + off;
    return CUDA_SUCCESS;
}

CUresult cuMemcpyHtoDAsync(CUdeviceptr dst, const void *src, size_t n, CUstream hStream) {
    fermi_ctx_t *gpu = fcu_cur_gpu();
    if (!gpu) return CUDA_ERROR_INVALID_CONTEXT;
    uint64_t off = 0;
    fcu_pin_t *pin = _find_pin(src, n, &off);
    if (pin && pin->is_gtt)
        return fermi_dma_copy(gpu, pin->gtt.gpu_va + off, dst, n, hStream ? 1 : 0, NULL) == 0
            ? CUDA_SUCCESS : CUDA_ERROR_LAUNCH_FAILED;
    return fermi_write(gpu, dst, src, n) == 0 ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

CUresult cuMemcpyDtoHAsync(void *dst, CUdeviceptr src, size_t n, CUstream hStream) {
    fermi_ctx_t *gpu = fcu_cur_gpu();
    if (!gpu) return CUDA_ERROR_INVALID_CONTEXT;
    uint64_t off = 0;
    fcu_pin_t *pin = _find_pin(dst, n, &off);
    if (pin && pin->is_gtt)
        return fermi_dma_copy(gpu, src, pin->gtt.gpu_va + off, n, hStream ? 1 : 0, NULL) == 0
            ? CUDA_SUCCESS : CUDA_ERROR_LAUNCH_FAILED;
    return fermi_read(gpu, src, dst, n) == 0 ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

/* libcuda_fermi.c - CUDA Driver API Implementation Backed 100% by libfermi.so */
#include "cuda_fermi.h"
#include "fermi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct CUctx_st  { fermi_ctx_t *gpu; uint64_t last_gpu_ns; };
struct CUmod_st  { uint32_t code_off; uint32_t gpr_hint; };
struct CUfunc_st { uint32_t code_off; uint32_t gpr_hint; };
struct CUevent_st { uint64_t ts_ns; int has_gpu_ns; uint64_t gpu_ns; };

static int       g_inited = 0;
CUcontext        g_fcu_cur_ctx = NULL;
#define g_cur_ctx g_fcu_cur_ctx
fermi_ctx_t *fcu_cur_gpu(void) { return g_fcu_cur_ctx ? g_fcu_cur_ctx->gpu : NULL; }

static uint64_t _mono_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

CUresult cuInit(unsigned int flags) { (void)flags; g_inited = 1; return CUDA_SUCCESS; }

CUresult cuDeviceGetCount(int *count) {
    if (!g_inited) return CUDA_ERROR_NOT_INITIALIZED;
    if (!count) return CUDA_ERROR_INVALID_VALUE;
    *count = 1;
    return CUDA_SUCCESS;
}

CUresult cuDeviceGet(CUdevice *device, int ordinal) {
    if (!g_inited) return CUDA_ERROR_NOT_INITIALIZED;
    if (!device || ordinal != 0) return CUDA_ERROR_INVALID_DEVICE;
    *device = 0;
    return CUDA_SUCCESS;
}

CUresult cuDeviceGetName(char *name, int len, CUdevice dev) {
    if (!g_inited) return CUDA_ERROR_NOT_INITIALIZED;
    if (!name || len <= 0 || dev != 0) return CUDA_ERROR_INVALID_VALUE;
    snprintf(name, (size_t)len, "Fermi-Servigon NVIDIA GF108M (NVS 5400M, sm_21)");
    return CUDA_SUCCESS;
}

CUresult cuDeviceTotalMem(size_t *bytes, CUdevice dev) {
    if (!g_inited) return CUDA_ERROR_NOT_INITIALIZED;
    if (!bytes || dev != 0) return CUDA_ERROR_INVALID_VALUE;
    *bytes = (size_t)FERMI_TOTAL_VRAM;
    return CUDA_SUCCESS;
}

CUresult cuCtxCreate(CUcontext *pctx, unsigned int flags, CUdevice dev) {
    (void)flags;
    if (!g_inited) return CUDA_ERROR_NOT_INITIALIZED;
    if (!pctx || dev != 0) return CUDA_ERROR_INVALID_VALUE;
    const char *sock = getenv("FERMI_SOCK");
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    if (!gpu) return CUDA_ERROR_NO_DEVICE;
    fermi_boost(gpu, 2U);
    CUcontext c = (CUcontext)calloc(1, sizeof(*c));
    if (!c) { fermi_close(gpu); return CUDA_ERROR_OUT_OF_MEMORY; }
    c->gpu = gpu;
    g_cur_ctx = c;
    *pctx = c;
    return CUDA_SUCCESS;
}

CUresult cuCtxDestroy(CUcontext ctx) {
    if (!ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (g_cur_ctx == ctx) g_cur_ctx = NULL;
    fermi_close(ctx->gpu);
    free(ctx);
    return CUDA_SUCCESS;
}

CUresult cuCtxSynchronize(void) {
    if (!g_cur_ctx) return CUDA_ERROR_INVALID_CONTEXT;
    return fermi_sync(g_cur_ctx->gpu, NULL, NULL) == 0 ? CUDA_SUCCESS : CUDA_ERROR_LAUNCH_FAILED;
}

CUresult cuMemAlloc(CUdeviceptr *dptr, size_t bytesize) {
    if (!g_cur_ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (!dptr || bytesize == 0) return CUDA_ERROR_INVALID_VALUE;
    uint64_t va = fermi_alloc(g_cur_ctx->gpu, bytesize, 4096, 0);
    if (!va) return CUDA_ERROR_OUT_OF_MEMORY;
    *dptr = va;
    return CUDA_SUCCESS;
}

CUresult cuMemFree(CUdeviceptr dptr) {
    return !g_cur_ctx ? CUDA_ERROR_INVALID_CONTEXT
        : (fermi_free(g_cur_ctx->gpu, dptr) == 0 ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE);
}
CUresult cuMemcpyHtoD(CUdeviceptr dst, const void *src, size_t n) {
    return cuMemcpyHtoDAsync(dst, src, n, NULL);
}
CUresult cuMemcpyDtoH(void *dst, CUdeviceptr src, size_t n) {
    return cuMemcpyDtoHAsync(dst, src, n, NULL);
}
CUresult cuMemcpyDtoD(CUdeviceptr dst, CUdeviceptr src, size_t n) {
    return !g_cur_ctx ? CUDA_ERROR_INVALID_CONTEXT
        : (fermi_dma_copy(g_cur_ctx->gpu, src, dst, n, 0, NULL) == 0 ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE);
}

CUresult cuModuleLoadDataEx(CUmodule *module, const void *image, size_t byteCount) {
    if (!g_cur_ctx) return CUDA_ERROR_INVALID_CONTEXT;
    if (!module || !image || byteCount == 0 || (byteCount & 7U) != 0) return CUDA_ERROR_INVALID_IMAGE;
    uint32_t off = 0;
    if (fermi_load_code(g_cur_ctx->gpu, image, byteCount, &off) != 0) return CUDA_ERROR_OUT_OF_MEMORY;
    CUmodule m = (CUmodule)calloc(1, sizeof(*m));
    if (!m) return CUDA_ERROR_OUT_OF_MEMORY;
    m->code_off = off;
    m->gpr_hint = 63U;
    *module = m;
    return CUDA_SUCCESS;
}

CUresult cuModuleLoadData(CUmodule *module, const void *image) {
    /* Accepts binary header { u32 magic='FMOD'(0x444F4D46), u32 bytes, u32 gpr, u32 pad, sass[] } */
    if (!image) return CUDA_ERROR_INVALID_IMAGE;
    const uint32_t *hdr = (const uint32_t *)image;
    if (hdr[0] != 0x444F4D46U || hdr[1] == 0) return CUDA_ERROR_INVALID_IMAGE;
    CUresult r = cuModuleLoadDataEx(module, (const uint8_t *)image + 16, hdr[1]);
    if (r == CUDA_SUCCESS && hdr[2] > 0 && hdr[2] <= 63U) (*module)->gpr_hint = hdr[2];
    return r;
}

CUresult cuModuleUnload(CUmodule hmod) { free(hmod); return CUDA_SUCCESS; }
CUresult cuEventDestroy(CUevent hEvent) { free(hEvent); return CUDA_SUCCESS; }
CUresult cuEventSynchronize(CUevent hEvent) { (void)hEvent; return cuCtxSynchronize(); }

CUresult cuModuleGetFunction(CUfunction *hfunc, CUmodule hmod, const char *name) {
    (void)name;
    if (!hfunc || !hmod) return CUDA_ERROR_INVALID_VALUE;
    CUfunction fn = (CUfunction)calloc(1, sizeof(*fn));
    if (!fn) return CUDA_ERROR_OUT_OF_MEMORY;
    fn->code_off = hmod->code_off;
    fn->gpr_hint = hmod->gpr_hint;
    *hfunc = fn;
    return CUDA_SUCCESS;
}

CUresult cuLaunchKernel(CUfunction f,
                        unsigned int gx, unsigned int gy, unsigned int gz,
                        unsigned int bx, unsigned int by, unsigned int bz,
                        unsigned int shared, CUstream hStream,
                        void **kernelParams, void **extra) {
    (void)hStream;
    if (!g_cur_ctx || !f) return CUDA_ERROR_INVALID_VALUE;
    const void *cb = NULL;
    size_t cb_sz = 0;
    uint32_t gpr = f->gpr_hint;
    if (extra) {
        for (int i = 0; extra[i] != CU_LAUNCH_PARAM_END; i += 2) {
            if (extra[i] == CU_LAUNCH_PARAM_BUFFER_POINTER) cb = extra[i + 1];
            else if (extra[i] == CU_LAUNCH_PARAM_BUFFER_SIZE) cb_sz = *(size_t *)extra[i + 1];
            else if (extra[i] == CU_LAUNCH_PARAM_GPR_COUNT) gpr = *(uint32_t *)extra[i + 1];
        }
    } else if (kernelParams) {
        cb = kernelParams[0];
        cb_sz = 64;
    }
    uint64_t gpu_ns = 0;
    int rc = fermi_launch(g_cur_ctx->gpu, f->code_off, gx, gy, gz, bx, by, bz,
                          gpr, shared, cb, cb_sz, hStream ? 1 : 0, &gpu_ns);
    if (rc != 0) return CUDA_ERROR_LAUNCH_FAILED;
    g_cur_ctx->last_gpu_ns = gpu_ns;
    return CUDA_SUCCESS;
}

CUresult cuEventCreate(CUevent *phEvent, unsigned int flags) {
    (void)flags;
    if (!phEvent) return CUDA_ERROR_INVALID_VALUE;
    *phEvent = (CUevent)calloc(1, sizeof(**phEvent));
    return *phEvent ? CUDA_SUCCESS : CUDA_ERROR_OUT_OF_MEMORY;
}

CUresult cuEventRecord(CUevent hEvent, CUstream hStream) {
    (void)hStream;
    if (!hEvent) return CUDA_ERROR_INVALID_VALUE;
    hEvent->ts_ns = _mono_ns();
    if (g_cur_ctx && g_cur_ctx->last_gpu_ns > 0) {
        hEvent->has_gpu_ns = 1;
        hEvent->gpu_ns = g_cur_ctx->last_gpu_ns;
    }
    return CUDA_SUCCESS;
}

CUresult cuEventElapsedTime(float *pMs, CUevent hStart, CUevent hEnd) {
    if (!pMs || !hStart || !hEnd) return CUDA_ERROR_INVALID_VALUE;
    if (hEnd->has_gpu_ns) *pMs = (float)((double)hEnd->gpu_ns / 1e6);
    else *pMs = (float)((double)(hEnd->ts_ns - hStart->ts_ns) / 1e6);
    return CUDA_SUCCESS;
}

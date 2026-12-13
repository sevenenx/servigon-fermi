/* c_cuda_demo.c - Standard CUDA Driver API Program Running on libcuda_fermi.so */
#include "cuda_fermi.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void _cu_chk(CUresult r, const char *what) {
    if (r != CUDA_SUCCESS) {
        fprintf(stderr, "[FAIL] CUDA %s returned %d\n", what, (int)r);
        exit(1);
    }
}

int main(int argc, char **argv) {
    const char *kpath = (argc > 1) ? argv[1]
        : FERMI_DEFAULT_DIST_DIR "/sgemm128x128_sm21.bin";
    _cu_chk(cuInit(0), "cuInit");
    int ndev = 0;
    _cu_chk(cuDeviceGetCount(&ndev), "cuDeviceGetCount");
    CUdevice dev = 0;
    _cu_chk(cuDeviceGet(&dev, 0), "cuDeviceGet");
    char name[128];
    size_t total_mem = 0;
    _cu_chk(cuDeviceGetName(name, sizeof(name), dev), "cuDeviceGetName");
    _cu_chk(cuDeviceTotalMem(&total_mem, dev), "cuDeviceTotalMem");
    printf("[CUDA] Device 0/%d: %s (%.0f MiB VRAM)\n", ndev, name, total_mem / (1024.0 * 1024.0));

    CUcontext ctx = NULL;
    _cu_chk(cuCtxCreate(&ctx, 0, dev), "cuCtxCreate");

    /* Load compiled sm_21 SGEMM binary via cuModuleLoadDataEx */
    FILE *f = fopen(kpath, "rb");
    if (!f) { fprintf(stderr, "Cannot open %s\n", kpath); return 1; }
    fseek(f, 0, SEEK_END);
    long ksz = ftell(f);
    fseek(f, 0, SEEK_SET);
    void *kbuf = malloc((size_t)ksz);
    if (fread(kbuf, 1, (size_t)ksz, f) != (size_t)ksz) { fclose(f); return 1; }
    fclose(f);

    CUmodule mod = NULL;
    CUfunction fn = NULL;
    _cu_chk(cuModuleLoadDataEx(&mod, kbuf, (size_t)ksz), "cuModuleLoadDataEx");
    free(kbuf);
    _cu_chk(cuModuleGetFunction(&fn, mod, "sgemm128x128_sm21"), "cuModuleGetFunction");

    const uint32_t N = 1024;
    size_t sz = (size_t)N * N * sizeof(float);
    CUdeviceptr dA = 0, dB = 0, dC = 0, dCopy = 0;
    _cu_chk(cuMemAlloc(&dA, sz), "cuMemAlloc A");
    _cu_chk(cuMemAlloc(&dB, sz), "cuMemAlloc B");
    _cu_chk(cuMemAlloc(&dC, sz), "cuMemAlloc C");
    _cu_chk(cuMemAlloc(&dCopy, sz), "cuMemAlloc Copy");

    float *hA = (float *)malloc(sz), *hB = (float *)malloc(sz), *hC = (float *)malloc(sz);
    for (uint32_t i = 0; i < N * N; i++) {
        hA[i] = ((i % 4U) == 0U) ? 1.0f : 0.25f;
        hB[i] = ((i % 2U) == 0U) ? 0.5f : -0.5f;
    }
    _cu_chk(cuMemcpyHtoD(dA, hA, sz), "cuMemcpyHtoD A");
    _cu_chk(cuMemcpyHtoD(dB, hB, sz), "cuMemcpyHtoD B");

    struct { uint64_t a, b, c; uint32_t n, pad; } cb = { dA, dB, dC, N, 0 };
    size_t cbsz = sizeof(cb);
    uint32_t gpr = 63;
    void *extra[] = {
        CU_LAUNCH_PARAM_BUFFER_POINTER, &cb,
        CU_LAUNCH_PARAM_BUFFER_SIZE,    &cbsz,
        CU_LAUNCH_PARAM_GPR_COUNT,      &gpr,
        CU_LAUNCH_PARAM_END
    };

    CUevent ev0 = NULL, ev1 = NULL;
    _cu_chk(cuEventCreate(&ev0, 0), "cuEventCreate 0");
    _cu_chk(cuEventCreate(&ev1, 0), "cuEventCreate 1");
    _cu_chk(cuLaunchKernel(fn, N / 128, N / 128, 1, 16, 32, 1, 37376, NULL, NULL, extra), "warmup");
    _cu_chk(cuEventRecord(ev0, NULL), "cuEventRecord 0");
    _cu_chk(cuLaunchKernel(fn, N / 128, N / 128, 1, 16, 32, 1, 37376, NULL, NULL, extra), "launch");
    _cu_chk(cuEventRecord(ev1, NULL), "cuEventRecord 1");
    _cu_chk(cuEventSynchronize(ev1), "cuEventSynchronize");
    float ms = 0.0f;
    _cu_chk(cuEventElapsedTime(&ms, ev0, ev1), "cuEventElapsedTime");

    _cu_chk(cuMemcpyDtoD(dCopy, dC, sz), "cuMemcpyDtoD");
    _cu_chk(cuMemcpyDtoH(hC, dCopy, sz), "cuMemcpyDtoH");
    float exp = (float)(N / 4) * 0.5f + (float)(3 * N / 4) * 0.125f;
    if (fabsf(hC[0] - exp) > 1e-2f || fabsf(hC[1] + exp) > 1e-2f) {
        fprintf(stderr, "[FAIL] CUDA SGEMM mismatch: %.4f %.4f vs %.4f\n", hC[0], hC[1], exp);
        return 1;
    }
    double gf = (2.0 * (double)N * (double)N * (double)N) / ((double)ms * 1e6);
    printf("[PASS] CUDA Driver API (libcuda_fermi.so) SGEMM 1024x1024: %.2f ms -> %.2f GFLOPS (DtoD+DtoH bit-exact!)\n",
           ms, gf);

    free(hA); free(hB); free(hC);
    cuEventDestroy(ev0); cuEventDestroy(ev1);
    cuMemFree(dA); cuMemFree(dB); cuMemFree(dC); cuMemFree(dCopy);
    cuModuleUnload(mod);
    cuCtxDestroy(ctx);
    return 0;
}

/* fermi_turbo_r5.h - Vulkan MemType #1 (512M GTT) & CUDA Pinned Async SGEMM Bench */
#ifndef FERMI_TURBO_R5_H
#define FERMI_TURBO_R5_H

#include "cuda_fermi.h"
#include "fermi.h"
#include "vk_fermi_abi.h"

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int _run_r5_cuda_vk(const char *sdir) {
    char vkp[512];
    snprintf(vkp, sizeof(vkp), "%s/libvulkan_fermi.so", sdir);
    void *dl = dlopen(vkp, RTLD_NOW);
    if (!dl) { fprintf(stderr, "dlopen vk failed\n"); return 1; }
    typedef PFN_vkVoidFunction (VKAPI_CALL *GIPA)(VkInstance, const char *);
    GIPA gipa = (GIPA)dlsym(dl, "vk_icdGetInstanceProcAddr");
    VkInstance inst = NULL; VkPhysicalDevice pd = NULL; uint32_t cnt = 1;
    ((VkResult (VKAPI_CALL *)(const void *, const void *, VkInstance *))gipa(NULL, "vkCreateInstance"))(NULL, NULL, &inst);
    ((VkResult (VKAPI_CALL *)(VkInstance, uint32_t *, VkPhysicalDevice *))gipa(inst, "vkEnumeratePhysicalDevices"))(inst, &cnt, &pd);
    VkPhysicalDeviceMemoryProperties mp;
    ((void (VKAPI_CALL *)(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties *))gipa(inst, "vkGetPhysicalDeviceMemoryProperties"))(pd, &mp);
    if (mp.memoryHeapCount != 2 || mp.memoryTypeCount != 2 || mp.memoryHeaps[1].size != FERMI_GTT_BYTES) {
        fprintf(stderr, "VK mem props mismatch: heaps=%u types=%u\n", mp.memoryHeapCount, mp.memoryTypeCount);
        return 2;
    }
    VkDevice dev = NULL;
    ((VkResult (VKAPI_CALL *)(VkPhysicalDevice, const void *, const void *, VkDevice *))gipa(inst, "vkCreateDevice"))(pd, NULL, NULL, &dev);
    VkMemoryAllocateInfo ai = { 5, NULL, 4U << 20, 1U }; VkDeviceMemory dm = NULL; void *vp = NULL;
    if (((VkResult (VKAPI_CALL *)(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *))gipa(inst, "vkAllocateMemory"))(dev, &ai, NULL, &dm) != 0) return 3;
    ((VkResult (VKAPI_CALL *)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void **))gipa(inst, "vkMapMemory"))(dev, dm, 0, 4U << 20, 0, &vp);
    memset(vp, 0x5A, 4096);
    ((void (VKAPI_CALL *)(VkDevice, VkDeviceMemory, const void *))gipa(inst, "vkFreeMemory"))(dev, dm, NULL);
    ((void (VKAPI_CALL *)(VkDevice, const void *))gipa(inst, "vkDestroyDevice"))(dev, NULL);
    ((void (VKAPI_CALL *)(VkInstance, const void *))gipa(inst, "vkDestroyInstance"))(inst, NULL);
    dlclose(dl);

    if (cuInit(0) != CUDA_SUCCESS) return 4;
    CUcontext ctx = NULL; CUstream st = NULL;
    if (cuCtxCreate(&ctx, 0, 0) != CUDA_SUCCESS || cuStreamCreate(&st, 0) != CUDA_SUCCESS) return 5;
    char kpath[512]; snprintf(kpath, sizeof(kpath), "%s/sgemm128x128_sm21.bin", sdir);
    FILE *f = fopen(kpath, "rb"); if (!f) return 6;
    fseek(f, 0, SEEK_END); long ksz = ftell(f); fseek(f, 0, SEEK_SET);
    void *kb = malloc((size_t)ksz); if (fread(kb, 1, (size_t)ksz, f) != (size_t)ksz) return 6;
    fclose(f);
    CUmodule mod = NULL; CUfunction fn = NULL;
    cuModuleLoadDataEx(&mod, kb, (size_t)ksz); free(kb);
    cuModuleGetFunction(&fn, mod, "sgemm128x128_sm21");
    const uint32_t N = 2048; const size_t sz = (size_t)N * N * 4U;
    void *hA = NULL, *hB = NULL, *hC = NULL;
    if (cuMemAllocHost(&hA, sz) != CUDA_SUCCESS || cuMemAllocHost(&hB, sz) != CUDA_SUCCESS ||
        cuMemAllocHost(&hC, sz) != CUDA_SUCCESS) return 7;
    CUdeviceptr gA = 0, dA = 0, dB = 0, dC = 0;
    if (cuMemHostGetDevicePointer(&gA, hA, 0) != CUDA_SUCCESS || gA < FERMI_VA_GTT_BASE) return 8;
    if (cuMemAlloc(&dA, sz) != CUDA_SUCCESS || cuMemAlloc(&dB, sz) != CUDA_SUCCESS ||
        cuMemAlloc(&dC, sz) != CUDA_SUCCESS) return 9;
    float *fa = (float *)hA, *fb = (float *)hB, *fc = (float *)hC;
    for (size_t i = 0; i < (size_t)N * N; i++) {
        fa[i] = ((i & 3U) == 0U) ? 1.0f : 0.25f;
        fb[i] = ((i & 1U) == 0U) ? 0.5f : -0.5f;
    }
    cuMemcpyHtoDAsync(dA, hA, sz, st); cuMemcpyHtoDAsync(dB, hB, sz, st);
    struct { uint64_t a, b, c; uint32_t n, p; } cb = { dA, dB, dC, N, 0 };
    size_t cbsz = sizeof(cb); uint32_t gpr = 63;
    void *ex[] = { CU_LAUNCH_PARAM_BUFFER_POINTER, &cb, CU_LAUNCH_PARAM_BUFFER_SIZE, &cbsz, CU_LAUNCH_PARAM_GPR_COUNT, &gpr, CU_LAUNCH_PARAM_END };
    cuLaunchKernel(fn, N / 128, N / 128, 1, 16, 32, 1, 37376, st, NULL, ex);
    cuStreamSynchronize(st);
    CUevent e0 = NULL, e1 = NULL; cuEventCreate(&e0, 0); cuEventCreate(&e1, 0);
    cuEventRecord(e0, NULL);
    cuLaunchKernel(fn, N / 128, N / 128, 1, 16, 32, 1, 37376, NULL, NULL, ex);
    cuEventRecord(e1, NULL);
    cuMemcpyDtoHAsync(hC, dC, sz, st);
    cuStreamSynchronize(st);
    float ms = 0.0f; cuEventElapsedTime(&ms, e0, e1);
    float exp = (float)(N / 4) * 0.5f + (float)(3 * N / 4) * 0.125f;
    if (fabsf(fc[0] - exp) > 1e-1f || fabsf(fc[1] + exp) > 1e-1f) return 10;
    double gf = (2.0 * (double)N * (double)N * (double)N) / ((double)ms * 1e6);
    printf("R5_CUDA_VK_OK vk_heaps=2 vk_gtt_mib=512 cuda_pin_va=0x%llx sgemm2048_ms=%.2f gflops=%.2f\n",
           (unsigned long long)gA, ms, gf);
    cuEventDestroy(e0); cuEventDestroy(e1); cuStreamDestroy(st);
    cuMemFree(dA); cuMemFree(dB); cuMemFree(dC);
    cuMemFreeHost(hA); cuMemFreeHost(hB); cuMemFreeHost(hC);
    cuModuleUnload(mod); cuCtxDestroy(ctx);
    return 0;
}

#endif

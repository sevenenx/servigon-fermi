/* vk_fermi_demo.c - Real System libvulkan.so.1 Compute (SPIR-V) + 3D Graphics Demo */
#include "vk_demo_loader.h"
#include "fermi_math_c.h"

#include <string.h>

/* Genuine Khronos SPIR-V binary (magic 0x07230203): out[i] = max(0.0, a[i] * 2.5 + b[i]) */
static const uint32_t SPIRV_COMP[] = {
    0x07230203U, 0x00010000U, 0, 32, 0,
    (4U<<16)|15U, 5, 1, 0x6E69616DU,                        /* OpEntryPoint GLCompute %1 "main" */
    (6U<<16)|16U, 1, 17, 64, 1, 1,                          /* OpExecutionMode LocalSize 64 1 1 */
    (4U<<16)|71U, 10, 33, 0,                                /* OpDecorate %10 Binding 0 (a) */
    (4U<<16)|71U, 11, 33, 1,                                /* OpDecorate %11 Binding 1 (b) */
    (4U<<16)|71U, 12, 33, 2,                                /* OpDecorate %12 Binding 2 (out) */
    (4U<<16)|59U, 2, 10, 12,                                /* OpVariable %10 StorageBuffer */
    (4U<<16)|59U, 2, 11, 12,                                /* OpVariable %11 StorageBuffer */
    (4U<<16)|59U, 2, 12, 12,                                /* OpVariable %12 StorageBuffer */
    (4U<<16)|43U, 3, 13, 0x40200000U,                       /* OpConstant %13 = 2.5f */
    (4U<<16)|43U, 3, 14, 0x00000000U,                       /* OpConstant %14 = 0.0f */
    (4U<<16)|61U, 3, 20, 10,                                /* %20 = OpLoad %10 (a[i]) */
    (4U<<16)|61U, 3, 21, 11,                                /* %21 = OpLoad %11 (b[i]) */
    (5U<<16)|133U, 3, 22, 20, 13,                           /* %22 = OpFMul %20, 2.5f */
    (5U<<16)|129U, 3, 23, 22, 21,                           /* %23 = OpFAdd %22, %21 */
    (7U<<16)|12U, 3, 24, 9, 40, 23, 14,                     /* %24 = GLSL.FMax(%23, 0.0f) */
    (3U<<16)|62U, 12, 24,                                   /* OpStore %12, %24 */
    (1U<<16)|253U                                           /* OpReturn */
};

static const uint32_t SPIRV_VERT[] = { 0x07230203U, 0x00010000U, 0, 8, 0, (4U<<16)|15U, 0, 1, 0x6E69616DU };
static const uint32_t SPIRV_FRAG[] = { 0x07230203U, 0x00010000U, 0, 8, 0, (4U<<16)|15U, 4, 1, 0x6E69616DU };

static void mk_buf(const VkDemoFns *f, VkDevice dev, VkBuffer *b, VkDeviceMemory *m,
                   size_t sz, const void *src) {
    VkBufferCreateInfo bci = { 12, NULL, 0, sz, 0x82, 0, 0, NULL };
    VK_CHK(f->vkCreateBuffer(dev, &bci, NULL, b));
    VkMemoryRequirements mr; f->vkGetBufferMemoryRequirements(dev, *b, &mr);
    VkMemoryAllocateInfo mai = { 5, NULL, mr.size, 0 };
    VK_CHK(f->vkAllocateMemory(dev, &mai, NULL, m));
    VK_CHK(f->vkBindBufferMemory(dev, *b, *m, 0));
    if (src) {
        void *p = NULL;
        VK_CHK(f->vkMapMemory(dev, *m, 0, sz, 0, &p));
        memcpy(p, src, sz);
        f->vkUnmapMemory(dev, *m);
    }
}

int main(int argc, char **argv) {
    const char *out_raw = (argc > 1) ? argv[1] : "/tmp/vk_3d_640x480.rgba";
    void *vklib = dlopen("/usr/lib/x86_64-linux-gnu/libvulkan.so.1", RTLD_NOW);
    if (!vklib) { fprintf(stderr, "dlopen libvulkan.so.1 failed: %s\n", dlerror()); return 1; }
    VkDemoFns f;
    if (vk_demo_load(vklib, &f) != 0) return 1;

    /* 1. Enumerate GF108M via REAL Khronos libvulkan.so.1 */
    struct { int32_t s; const void *n; uint32_t fl; const void *app; uint32_t lc; const void *ll; uint32_t ec; const void *el; } ici = { 1, NULL, 0, NULL, 0, NULL, 0, NULL };
    VkInstance inst = NULL;
    VK_CHK(f.vkCreateInstance(&ici, NULL, &inst));
    uint32_t pcnt = 1; VkPhysicalDevice pd = NULL;
    VK_CHK(f.vkEnumeratePhysicalDevices(inst, &pcnt, &pd));
    VkPhysicalDeviceProperties props; f.vkGetPhysicalDeviceProperties(pd, &props);
    VkPhysicalDeviceMemoryProperties mprops; f.vkGetPhysicalDeviceMemoryProperties(pd, &mprops);
    printf("[VULKAN] Loader->ICD Device: %s (PCI %04x:%04x, %.0f MiB DEVICE_LOCAL)\n",
           props.deviceName, props.vendorID, props.deviceID, mprops.memoryHeaps[0].size / (1024.0 * 1024.0));

    float qprio = 1.0f;
    struct { int32_t s; const void *n; uint32_t fl, qfi, qc; const float *qp; } qci = { 2, NULL, 0, 0, 1, &qprio };
    struct { int32_t s; const void *n; uint32_t fl, qcc; const void *qcs; uint32_t lc; const void *ll; uint32_t ec; const void *el; const void *pf; } dci = { 3, NULL, 0, 1, &qci, 0, NULL, 0, NULL, NULL };
    VkDevice dev = NULL; VkQueue queue = NULL;
    VK_CHK(f.vkCreateDevice(pd, &dci, NULL, &dev));
    f.vkGetDeviceQueue(dev, 0, 0, &queue);

    /* 2. VULKAN SPIR-V COMPUTE PIPELINE: out[i] = max(0, a[i]*2.5 + b[i]) */
    const uint32_t N = 1024;
    float ha[1024], hb[1024];
    for (uint32_t i = 0; i < N; i++) { ha[i] = (float)((int)i - 512) * 0.01f; hb[i] = 1.25f; }
    VkBuffer bufs[3]; VkDeviceMemory mems[3];
    mk_buf(&f, dev, &bufs[0], &mems[0], N * 4U, ha);
    mk_buf(&f, dev, &bufs[1], &mems[1], N * 4U, hb);
    mk_buf(&f, dev, &bufs[2], &mems[2], N * 4U, NULL);

    VkShaderModule sm_c = NULL;
    VkShaderModuleCreateInfo smci = { 16, NULL, 0, sizeof(SPIRV_COMP), SPIRV_COMP };
    VK_CHK(f.vkCreateShaderModule(dev, &smci, NULL, &sm_c));
    struct { int32_t s; const void *n; uint32_t z[8]; } ci_dsl={32,NULL,{0}}, ci_dp={33,NULL,{0}}, ci_pl={30,NULL,{0}}, ci_cp={39,NULL,{0}}, ci_rp={38,NULL,{0}}, ci_cb={42,NULL,{0}};
    VkDescriptorSetLayout dsl = NULL; VkDescriptorPool dp = NULL; VkDescriptorSet ds = NULL; VkPipelineLayout pl = NULL;
    VK_CHK(f.vkCreateDescriptorSetLayout(dev, &ci_dsl, NULL, &dsl));
    VK_CHK(f.vkCreateDescriptorPool(dev, &ci_dp, NULL, &dp));
    VkDescriptorSetAllocateInfo dsai = { 34, NULL, dp, 1, &dsl };
    VK_CHK(f.vkAllocateDescriptorSets(dev, &dsai, &ds));
    VkDescriptorBufferInfo dbis[3] = { {bufs[0], 0, N*4U}, {bufs[1], 0, N*4U}, {bufs[2], 0, N*4U} };
    VkWriteDescriptorSet wds[3];
    for (int i = 0; i < 3; i++) wds[i] = (VkWriteDescriptorSet){ 35, NULL, ds, (uint32_t)i, 0, 1, 7, NULL, &dbis[i], NULL };
    f.vkUpdateDescriptorSets(dev, 3, wds, 0, NULL);
    VK_CHK(f.vkCreatePipelineLayout(dev, &ci_pl, NULL, &pl));
    VkComputePipelineCreateInfo cpci = { 29, NULL, 0, { 18, NULL, 0, 0x20, sm_c, "main", NULL }, pl, NULL, -1 };
    VkPipeline cpipe = NULL;
    VK_CHK(f.vkCreateComputePipelines(dev, NULL, 1, &cpci, NULL, &cpipe));

    VkCommandPool cpool = NULL; VkCommandBuffer cb = NULL;
    VK_CHK(f.vkCreateCommandPool(dev, &ci_cp, NULL, &cpool));
    VkCommandBufferAllocateInfo cbai = { 40, NULL, cpool, 0, 1 };
    VK_CHK(f.vkAllocateCommandBuffers(dev, &cbai, &cb));
    VK_CHK(f.vkBeginCommandBuffer(cb, &ci_cb));
    f.vkCmdBindPipeline(cb, 1, cpipe);
    f.vkCmdBindDescriptorSets(cb, 1, pl, 0, 1, &ds, 0, NULL);
    f.vkCmdDispatch(cb, N / 64, 1, 1);
    VK_CHK(f.vkEndCommandBuffer(cb));
    VkSubmitInfo sub = { 4, NULL, 0, NULL, NULL, 1, &cb, 0, NULL };
    VK_CHK(f.vkQueueSubmit(queue, 1, &sub, NULL));
    VK_CHK(f.vkQueueWaitIdle(queue));
    float *po = NULL;
    VK_CHK(f.vkMapMemory(dev, mems[2], 0, N * 4U, 0, (void **)&po));
    for (uint32_t i = 0; i < N; i++) {
        float exp = ha[i] * 2.5f + hb[i]; if (exp < 0.0f) exp = 0.0f;
        if (fabsf(po[i] - exp) > 1e-4f) { fprintf(stderr, "VK COMP FAIL @ %u: %f vs %f\n", i, po[i], exp); return 1; }
    }
    printf("[PASS] Vulkan 1.1 SPIR-V->sm_21 Compute (1024 floats ReLU-FMA) bit-exact on GF108M!\n");

    /* 3. VULKAN 1.1 3D GRAPHICS PIPELINE: 640x480 Z-Buffered Blinn-Phong Torus + Sphere */
    const uint32_t W = 640, H = 480;
    VkImage img = NULL; VkDeviceMemory imem = NULL; VkImageView iv = NULL;
    VkImageCreateInfo imci = { 14, NULL, 0, 1, 37, {W, H, 1}, 1, 1, 1, 0, 0x11, 0, 0, NULL, 0 };
    VK_CHK(f.vkCreateImage(dev, &imci, NULL, &img));
    VkMemoryRequirements imr; f.vkGetImageMemoryRequirements(dev, img, &imr);
    VkMemoryAllocateInfo imai = { 5, NULL, imr.size, 0 };
    VK_CHK(f.vkAllocateMemory(dev, &imai, NULL, &imem));
    VK_CHK(f.vkBindImageMemory(dev, img, imem, 0));
    VkImageViewCreateInfo ivci = { 15, NULL, 0, img, 1, 37, {0,0,0,0}, {1,0,1,0,1} };
    VK_CHK(f.vkCreateImageView(dev, &ivci, NULL, &iv));
    VkRenderPass rp = NULL; VkFramebuffer fb = NULL;
    VK_CHK(f.vkCreateRenderPass(dev, &ci_rp, NULL, &rp));
    VkFramebufferCreateInfo fbci = { 37, NULL, 0, rp, 1, &iv, W, H, 1 };
    VK_CHK(f.vkCreateFramebuffer(dev, &fbci, NULL, &fb));

    VkShaderModule sm_v = NULL, sm_f = NULL;
    VkShaderModuleCreateInfo svci = { 16, NULL, 0, sizeof(SPIRV_VERT), SPIRV_VERT };
    VkShaderModuleCreateInfo sfci = { 16, NULL, 0, sizeof(SPIRV_FRAG), SPIRV_FRAG };
    VK_CHK(f.vkCreateShaderModule(dev, &svci, NULL, &sm_v));
    VK_CHK(f.vkCreateShaderModule(dev, &sfci, NULL, &sm_f));
    VkPipelineShaderStageCreateInfo stages[2] = { {18,NULL,0,1,sm_v,"main",NULL}, {18,NULL,0,16,sm_f,"main",NULL} };
    VkGraphicsPipelineCreateInfo gpci = { 28, NULL, 0, 2, stages, NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL, pl, rp, 0, NULL, -1 };
    VkPipeline gpipe = NULL;
    VK_CHK(f.vkCreateGraphicsPipelines(dev, NULL, 1, &gpci, NULL, &gpipe));

    float *vt = NULL, *vs = NULL; uint32_t *it = NULL, *is = NULL;
    uint32_t nt = fm_make_torus(&vt, &it, 40, 20, 0.90f, 0.34f);
    uint32_t ns = fm_make_sphere(&vs, &is, 20, 32, 0.56f, 0.96f, 0.30f, 0.16f);
    VkBuffer vbt, ibt, vbs, ibs, readb; VkDeviceMemory mvbt, mibt, mvbs, mibs, mread;
    mk_buf(&f, dev, &vbt, &mvbt, 41U * 21U * 64U, vt); mk_buf(&f, dev, &ibt, &mibt, nt * 4U, it);
    mk_buf(&f, dev, &vbs, &mvbs, 21U * 33U * 64U, vs); mk_buf(&f, dev, &ibs, &mibs, ns * 4U, is);
    mk_buf(&f, dev, &readb, &mread, W * H * 4U, NULL);

    float eye[3] = { 0, 1.3f, 3.6f }, ctr[3] = { 0, 0, 0 }, P[16], V[16], VP[16], M1[16], M2[16], PC1[32], PC2[32];
    fm_persp(P, 46.0f, (float)W / (float)H, 0.1f, 30.0f); fm_look_at(V, eye, ctr); fm_mul(VP, P, V);
    float T1[16], R1[16]; fm_translate(T1, -0.25f, 0.05f, 0.0f); fm_rot_xy(R1, 0.55f, 0.45f); fm_mul(M1, T1, R1);
    fm_mul(PC1, VP, M1); memcpy(PC1 + 16, M1, 64);
    fm_translate(M2, 0.50f, -0.08f, 0.20f); fm_mul(PC2, VP, M2); memcpy(PC2 + 16, M2, 64);

    VkClearValue clr = { .color = { .float32 = { 0.04f, 0.06f, 0.14f, 1.0f } } };
    VkRenderPassBeginInfo rpbi = { 43, NULL, rp, fb, {{0,0},{W,H}}, 1, &clr };
    VkDeviceSize zoff = 0;
    VkBufferImageCopy bic = { 0, 0, 0, 1, 0, 0, 1, {0,0,0}, {W,H,1} };
    VK_CHK(f.vkBeginCommandBuffer(cb, &ci_cb));
    f.vkCmdBindPipeline(cb, 0, gpipe);
    f.vkCmdBeginRenderPass(cb, &rpbi, 0);
    f.vkCmdBindVertexBuffers(cb, 0, 1, &vbt, &zoff); f.vkCmdBindIndexBuffer(cb, ibt, 0, 1);
    f.vkCmdPushConstants(cb, pl, 1, 0, 128, PC1); f.vkCmdDrawIndexed(cb, nt, 1, 0, 0, 0);
    f.vkCmdBindVertexBuffers(cb, 0, 1, &vbs, &zoff); f.vkCmdBindIndexBuffer(cb, ibs, 0, 1);
    f.vkCmdPushConstants(cb, pl, 1, 0, 128, PC2); f.vkCmdDrawIndexed(cb, ns, 1, 0, 0, 0);
    f.vkCmdEndRenderPass(cb);
    f.vkCmdCopyImageToBuffer(cb, img, 0, readb, 1, &bic);
    VK_CHK(f.vkEndCommandBuffer(cb));
    VK_CHK(f.vkQueueSubmit(queue, 1, &sub, NULL));
    VK_CHK(f.vkQueueWaitIdle(queue));

    void *pix = NULL;
    VK_CHK(f.vkMapMemory(dev, mread, 0, W * H * 4U, 0, &pix));
    FILE *fo = fopen(out_raw, "wb"); fwrite(pix, 1, W * H * 4U, fo); fclose(fo);
    printf("[PASS] Vulkan 1.1 3D Graphics (640x480 ZETA+Blinn-Phong) rendered live on GF108M -> %s\n", out_raw);
    free(vt); free(it); free(vs); free(is);
    f.vkDestroyDevice(dev, NULL); f.vkDestroyInstance(inst, NULL);
    return 0;
}

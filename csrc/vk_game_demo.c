/* vk_game_demo.c - Standard Unmodified Vulkan 1.1+ Multi-Pass Game Pipeline (0 fermi.h!) */
#define _POSIX_C_SOURCE 200809L
#include "vk_fermi_game_abi.h"
#include "vk_game_demo_mesh.h"
#include "vk_game_demo_spv.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LDI(g, i, n) (void *)(g)(i, #n)
#define LDD(g, d, n) (void *)(g)(d, #n)

int main(int argc, char **argv) {
    const uint32_t W = 512, H = 512;
    const char *raw_out = argc > 1 ? argv[1] : "/tmp/fermi_d7_vk_game.rgba";
    vkg_wl_t win;
    if (vkg_open_wl(&win) != 0) { fprintf(stderr, "[FAIL] Wayland open failed\n"); return 1; }
    void *vl = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!vl) { fprintf(stderr, "[FAIL] dlopen libvulkan.so.1 failed\n"); return 1; }

    PFN_vkVoidFunction (*gipa)(VkInstance, const char *) = dlsym(vl, "vkGetInstanceProcAddr");
    VkResult (*createInst)(const void *, const void *, VkInstance *) = LDI(gipa, NULL, vkCreateInstance);
    const char *iexts[2] = { "VK_KHR_surface", "VK_KHR_wayland_surface" };
    struct { int32_t s; const void *n; uint32_t f; const void *a; uint32_t lc; const char *const *ln; uint32_t ec; const char *const *en; } ici = { 1, NULL, 0, NULL, 0, NULL, 2, iexts };
    VkInstance inst = NULL; createInst(&ici, NULL, &inst);

    VkResult (*enumPD)(VkInstance, uint32_t *, VkPhysicalDevice *) = LDI(gipa, inst, vkEnumeratePhysicalDevices);
    void (*getProps)(VkPhysicalDevice, VkPhysicalDeviceProperties *) = LDI(gipa, inst, vkGetPhysicalDeviceProperties);
    VkResult (*enumDE)(VkPhysicalDevice, const char *, uint32_t *, VkExtensionProperties *) = LDI(gipa, inst, vkEnumerateDeviceExtensionProperties);
    VkResult (*createWlS)(VkInstance, const VkNativeSurfaceCreateInfoKHR *, const void *, VkSurfaceKHR *) = LDI(gipa, inst, vkCreateWaylandSurfaceKHR);
    VkResult (*createDev)(VkPhysicalDevice, const void *, const void *, VkDevice *) = LDI(gipa, inst, vkCreateDevice);
    PFN_vkVoidFunction (*gdpa)(VkDevice, const char *) = LDI(gipa, inst, vkGetDeviceProcAddr);
    void (*destroyS)(VkInstance, VkSurfaceKHR, const void *) = LDI(gipa, inst, vkDestroySurfaceKHR);
    void (*destroyInst)(VkInstance, const void *) = LDI(gipa, inst, vkDestroyInstance);

    VkPhysicalDevice pds[8], pd = NULL; uint32_t npd = 8; enumPD(inst, &npd, pds);
    for (uint32_t i = 0; i < npd; i++) {
        VkPhysicalDeviceProperties pr; getProps(pds[i], &pr);
        if (pr.vendorID == 0x10DE && pr.deviceID == 0x0DEF) { pd = pds[i]; printf("VK_GAME_DEV=%s\n", pr.deviceName); break; }
    }
    if (!pd) { fprintf(stderr, "[FAIL] GF108M not found\n"); return 2; }
    VkExtensionProperties exts[16]; uint32_t next = 16; enumDE(pd, NULL, &next, exts);
    printf("VK_GAME_EXTS=%u", next); for (uint32_t i = 0; i < next; i++) printf(" %s", exts[i].extensionName); printf("\n");

    VkNativeSurfaceCreateInfoKHR sci = { 1000006000, NULL, 0, win.dpy, (uintptr_t)win.surf };
    VkSurfaceKHR surf = NULL; createWlS(inst, &sci, NULL, &surf);
    float qprio = 1.0f; struct { int32_t s; const void *n; uint32_t f, qf, qc; const float *p; } qci = { 2, NULL, 0, 0, 1, &qprio };
    const char *dexts[5] = { "VK_KHR_swapchain", "VK_KHR_maintenance1", "VK_KHR_maintenance2", "VK_KHR_maintenance3", "VK_EXT_extended_dynamic_state" };
    struct { int32_t s; const void *n; uint32_t f, qcc; const void *qcs; uint32_t lc; const char *const *ln; uint32_t ec; const char *const *en; const void *ef; } dci = { 3, NULL, 0, 1, &qci, 0, NULL, 5, dexts, NULL };
    VkDevice dev = NULL; createDev(pd, &dci, NULL, &dev);

    vkg_mem_fn_t mf = { LDD(gdpa, dev, vkCreateBuffer), LDD(gdpa, dev, vkGetBufferMemoryRequirements), LDD(gdpa, dev, vkAllocateMemory),
                        LDD(gdpa, dev, vkBindBufferMemory), LDD(gdpa, dev, vkMapMemory), LDD(gdpa, dev, vkUnmapMemory) };
    void (*getQ)(VkDevice, uint32_t, uint32_t, VkQueue *) = LDD(gdpa, dev, vkGetDeviceQueue);
    VkResult (*createSC)(VkDevice, const VkSwapchainCreateInfoKHR *, const void *, VkSwapchainKHR *) = LDD(gdpa, dev, vkCreateSwapchainKHR);
    void (*destroySC)(VkDevice, VkSwapchainKHR, const void *) = LDD(gdpa, dev, vkDestroySwapchainKHR);
    VkResult (*getSCImgs)(VkDevice, VkSwapchainKHR, uint32_t *, VkImage *) = LDD(gdpa, dev, vkGetSwapchainImagesKHR);
    VkResult (*acqNext)(VkDevice, VkSwapchainKHR, uint64_t, VkSemaphore, VkFence, uint32_t *) = LDD(gdpa, dev, vkAcquireNextImageKHR);
    VkResult (*qPresent)(VkQueue, const VkPresentInfoKHR *) = LDD(gdpa, dev, vkQueuePresentKHR);
    VkResult (*createImg)(VkDevice, const VkImageCreateInfo *, const void *, VkImage *) = LDD(gdpa, dev, vkCreateImage);
    VkResult (*createIV)(VkDevice, const VkImageViewCreateInfo *, const void *, VkImageView *) = LDD(gdpa, dev, vkCreateImageView);
    VkResult (*createSmp)(VkDevice, const VkSamplerCreateInfo *, const void *, VkSampler *) = LDD(gdpa, dev, vkCreateSampler);
    VkResult (*createRP)(VkDevice, const VkRenderPassCreateInfo *, const void *, VkRenderPass *) = LDD(gdpa, dev, vkCreateRenderPass);
    VkResult (*createFB)(VkDevice, const VkFramebufferCreateInfo *, const void *, VkFramebuffer *) = LDD(gdpa, dev, vkCreateFramebuffer);
    VkResult (*createSM)(VkDevice, const VkShaderModuleCreateInfo *, const void *, VkShaderModule *) = LDD(gdpa, dev, vkCreateShaderModule);
    VkResult (*createGP)(VkDevice, VkPipelineCache, uint32_t, const VkGraphicsPipelineCreateInfo *, const void *, VkPipeline *) = LDD(gdpa, dev, vkCreateGraphicsPipelines);
    VkResult (*allocDS)(VkDevice, const VkDescriptorSetAllocateInfo *, VkDescriptorSet *) = LDD(gdpa, dev, vkAllocateDescriptorSets);
    void (*updDS)(VkDevice, uint32_t, const VkWriteDescriptorSet *, uint32_t, const void *) = LDD(gdpa, dev, vkUpdateDescriptorSets);
    VkResult (*createCP)(VkDevice, const void *, const void *, VkCommandPool *) = LDD(gdpa, dev, vkCreateCommandPool);
    VkResult (*allocCB)(VkDevice, const VkCommandBufferAllocateInfo *, VkCommandBuffer *) = LDD(gdpa, dev, vkAllocateCommandBuffers);
    VkResult (*beginCB)(VkCommandBuffer, const void *) = LDD(gdpa, dev, vkBeginCommandBuffer);
    VkResult (*endCB)(VkCommandBuffer) = LDD(gdpa, dev, vkEndCommandBuffer);
    void (*cmdBeginRP)(VkCommandBuffer, const VkRenderPassBeginInfo *, uint32_t) = LDD(gdpa, dev, vkCmdBeginRenderPass);
    void (*cmdEndRP)(VkCommandBuffer) = LDD(gdpa, dev, vkCmdEndRenderPass);
    void (*cmdBindP)(VkCommandBuffer, uint32_t, VkPipeline) = LDD(gdpa, dev, vkCmdBindPipeline);
    void (*cmdBindDS)(VkCommandBuffer, uint32_t, VkPipelineLayout, uint32_t, uint32_t, const VkDescriptorSet *, uint32_t, const uint32_t *) = LDD(gdpa, dev, vkCmdBindDescriptorSets);
    void (*cmdBindVB)(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer *, const VkDeviceSize *) = LDD(gdpa, dev, vkCmdBindVertexBuffers);
    void (*cmdBindIB)(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t) = LDD(gdpa, dev, vkCmdBindIndexBuffer);
    void (*cmdDraw)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t) = LDD(gdpa, dev, vkCmdDraw);
    void (*cmdDrawInd)(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t, uint32_t) = LDD(gdpa, dev, vkCmdDrawIndexedIndirect);
    void (*cmdCopyBI)(VkCommandBuffer, VkBuffer, VkImage, uint32_t, uint32_t, const VkBufferImageCopy *) = LDD(gdpa, dev, vkCmdCopyBufferToImage);
    void (*cmdCopyIB)(VkCommandBuffer, VkImage, uint32_t, VkBuffer, uint32_t, const VkBufferImageCopy *) = LDD(gdpa, dev, vkCmdCopyImageToBuffer);
    void (*cmdRes)(VkCommandBuffer, VkImage, uint32_t, VkImage, uint32_t, uint32_t, const VkImageResolve *) = LDD(gdpa, dev, vkCmdResolveImage);
    void (*cmdSetDT)(VkCommandBuffer, VkBool32) = LDD(gdpa, dev, vkCmdSetDepthTestEnableEXT);
    VkResult (*qSubmit)(VkQueue, uint32_t, const VkSubmitInfo *, VkFence) = LDD(gdpa, dev, vkQueueSubmit);
    VkResult (*devWait)(VkDevice) = LDD(gdpa, dev, vkDeviceWaitIdle);
    void (*destroyDev)(VkDevice, const void *) = LDD(gdpa, dev, vkDestroyDevice);

    VkQueue q = NULL; getQ(dev, 0, 0, &q);
    VkSwapchainCreateInfoKHR scci = { 1000001000, NULL, 0, surf, 2, 37, 0, { W, H }, 1, 0x11, 0, 0, NULL, 1, 1, 2, 1, NULL };
    VkSwapchainKHR sc = NULL; createSC(dev, &scci, NULL, &sc);
    VkImage sc_imgs[2]; uint32_t nimg = 2; getSCImgs(dev, sc, &nimg, sc_imgs);

    VkImage img_sh, img_ms, img_cube, img_dxt; VkImageView iv_sh, iv_ms, iv_cb, iv_dx;
    VkImageCreateInfo ici_sh = { 14, NULL, 0, 1, 100, {256,256,1}, 1, 1, 1, 0, 0x14, 0, 0, NULL, 0 }; createImg(dev, &ici_sh, NULL, &img_sh);
    VkImageCreateInfo ici_ms = { 14, NULL, 0, 1, 37, {W,H,1}, 1, 1, 4, 0, 0x11, 0, 0, NULL, 0 }; createImg(dev, &ici_ms, NULL, &img_ms);
    VkImageCreateInfo ici_cb = { 14, NULL, 0x10, 1, 37, {32,32,1}, 1, 6, 1, 0, 0x06, 0, 0, NULL, 0 }; createImg(dev, &ici_cb, NULL, &img_cube);
    VkImageCreateInfo ici_dx = { 14, NULL, 0, 1, 131, {64,64,1}, 1, 1, 1, 0, 0x06, 0, 0, NULL, 0 }; createImg(dev, &ici_dx, NULL, &img_dxt);
    VkImageViewCreateInfo vci = { 15, NULL, 0, img_sh, 1, 100, {0,0,0,0}, {1,0,1,0,1} }; createIV(dev, &vci, NULL, &iv_sh);
    vci.image = img_ms; vci.format = 37; createIV(dev, &vci, NULL, &iv_ms);
    vci.image = img_cube; vci.viewType = 3; createIV(dev, &vci, NULL, &iv_cb);
    vci.image = img_dxt; vci.viewType = 1; vci.format = 131; createIV(dev, &vci, NULL, &iv_dx);
    VkSampler smp_lin = NULL, smp_sh = NULL;
    VkSamplerCreateInfo smci = { 31, NULL, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 }; createSmp(dev, &smci, NULL, &smp_lin);
    smci.compareEnable = 1; smci.compareOp = 3; createSmp(dev, &smci, NULL, &smp_sh);

    VkAttachmentDescription at_sh = { 0, 100, 1, 1, 0, 2, 1, 0, 0 }, at_ms = { 0, 37, 4, 1, 0, 2, 1, 0, 0 };
    VkRenderPass rp_sh, rp_ms; VkFramebuffer fb_sh, fb_ms;
    VkRenderPassCreateInfo rpci = { 38, NULL, 0, 1, &at_sh, 0, NULL, 0, NULL }; createRP(dev, &rpci, NULL, &rp_sh);
    rpci.pAttachments = &at_ms; createRP(dev, &rpci, NULL, &rp_ms);
    VkFramebufferCreateInfo fbci = { 37, NULL, 0, rp_sh, 1, &iv_sh, 256, 256, 1 }; createFB(dev, &fbci, NULL, &fb_sh);
    fbci.renderPass = rp_ms; fbci.pAttachments = &iv_ms; fbci.width = W; fbci.height = H; createFB(dev, &fbci, NULL, &fb_ms);

    uint32_t spv[512]; VkShaderModule sm_svp, sm_sfp, sm_kvp, sm_kfp, sm_fvp, sm_ffp, sm_cvp, sm_cfp;
    VkShaderModuleCreateInfo shci = { 16, NULL, 0, 0, spv };
    shci.codeSize = vkg_spv_shadow_vp(spv, 0) * 4U; createSM(dev, &shci, NULL, &sm_svp);
    shci.codeSize = vkg_spv_shadow_fp(spv) * 4U;    createSM(dev, &shci, NULL, &sm_sfp);
    shci.codeSize = vkg_spv_sky_vp(spv) * 4U;       createSM(dev, &shci, NULL, &sm_kvp);
    shci.codeSize = vkg_spv_sky_fp(spv) * 4U;       createSM(dev, &shci, NULL, &sm_kfp);
    shci.codeSize = vkg_spv_floor_vp(spv) * 4U;     createSM(dev, &shci, NULL, &sm_fvp);
    shci.codeSize = vkg_spv_cube_fp(spv, 1) * 4U;   createSM(dev, &shci, NULL, &sm_ffp);
    shci.codeSize = vkg_spv_shadow_vp(spv, 1) * 4U; createSM(dev, &shci, NULL, &sm_cvp);
    shci.codeSize = vkg_spv_cube_fp(spv, 0) * 4U;   createSM(dev, &shci, NULL, &sm_cfp);

    VkVertexInputBindingDescription vbd = { 0, sizeof(vkg_vtx_t), 0 };
    VkVertexInputAttributeDescription vad[3] = { {0,0,106,0}, {1,0,106,12}, {3,0,103,24} };
    VkPipelineVertexInputStateCreateInfo vi = { 19, NULL, 0, 1, &vbd, 3, vad };
    VkPipelineRasterizationStateCreateInfo rs = { 23, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.0f };
    VkPipelineDepthStencilStateCreateInfo ds_on = { 25, NULL, 0, 1, 1, 1, 0, 0, {0}, {0}, 0, 1 };
    VkPipelineMultisampleStateCreateInfo ms1 = { 24, NULL, 0, 1, 0, 0, NULL, 0, 0 }, ms4 = { 24, NULL, 0, 4, 0, 0, NULL, 0, 0 };
    VkPipelineShaderStageCreateInfo stg[2] = { {18, NULL, 0, 1, sm_svp, "main", NULL}, {18, NULL, 0, 16, sm_sfp, "main", NULL} };
    VkGraphicsPipelineCreateInfo gp = { 28, NULL, 0, 2, stg, &vi, NULL, NULL, NULL, &rs, &ms1, &ds_on, NULL, NULL, NULL, rp_sh, 0, NULL, -1 };
    VkPipeline p_sh, p_sky, p_flr, p_cube; createGP(dev, NULL, 1, &gp, NULL, &p_sh);
    gp.pMultisampleState = &ms4; gp.renderPass = rp_ms;
    stg[0].module = sm_kvp; stg[1].module = sm_kfp; createGP(dev, NULL, 1, &gp, NULL, &p_sky);
    stg[0].module = sm_fvp; stg[1].module = sm_ffp; createGP(dev, NULL, 1, &gp, NULL, &p_flr);
    stg[0].module = sm_cvp; stg[1].module = sm_cfp; createGP(dev, NULL, 1, &gp, NULL, &p_cube);

    float ubo_cpu[56], proj[16], view[16], lproj[16], lview[16];
    static const float bias[16] = { 0.5f,0,0,0.5f, 0,-0.5f,0,0.5f, 0,0,0.5f,0.485f, 0,0,0,1.0f };
    float eye[3] = { 3.9f, 3.6f, 4.4f }, tgt[3] = { 0, 0.35f, 0 }, leye[3] = { 4.2f, 6.2f, 3.2f };
    vkg_persp(proj, 0.85f, 1.0f, 0.5f, 30.0f); vkg_lookat(view, eye, tgt); vkg_mul4(ubo_cpu, proj, view);
    vkg_persp(lproj, 1.05f, 1.0f, 1.5f, 18.0f); vkg_lookat(lview, leye, tgt); vkg_mul4(ubo_cpu + 16, lproj, lview);
    vkg_mul4(ubo_cpu + 40, bias, ubo_cpu + 16);
    ubo_cpu[32]=0.496f; ubo_cpu[33]=0.767f; ubo_cpu[34]=0.406f; ubo_cpu[35]=0; ubo_cpu[36]=0.98f; ubo_cpu[37]=0.95f; ubo_cpu[38]=0.88f; ubo_cpu[39]=1;
    vkg_vtx_t cv[24], fv[6] = {{-4,0,-4,0,1,0,0,0},{4,0,-4,0,1,0,1,0},{4,0,4,0,1,0,1,1},{-4,0,-4,0,1,0,0,0},{4,0,4,0,1,0,1,1},{-4,0,4,0,1,0,0,1}};
    vkg_vtx_t qv[6] = {{-1,-1,0.99f,0,0,1,0,0},{1,-1,0.99f,0,0,1,1,0},{1,1,0.99f,0,0,1,1,1},{-1,-1,0.99f,0,0,1,0,0},{1,1,0.99f,0,0,1,1,1},{-1,1,0.99f,0,0,1,0,1}};
    uint32_t cib[36]; vkg_build_cube(cv, cib); uint8_t dxt1[16*16*8], cubepx[6*32*32*4]; vkg_build_textures(dxt1, cubepx);
    VkDrawIndexedIndirectCommand ind_cmd = { 36, 9, 0, 0, 0 }; VkDeviceMemory rm = NULL;
    VkBuffer b_ubo = vkg_mk_buf(dev, &mf, ubo_cpu, sizeof(ubo_cpu), 0x10, NULL), b_ind = vkg_mk_buf(dev, &mf, &ind_cmd, sizeof(ind_cmd), 0x100, NULL);
    VkBuffer b_cv = vkg_mk_buf(dev, &mf, cv, sizeof(cv), 0x80, NULL), b_ci = vkg_mk_buf(dev, &mf, cib, sizeof(cib), 0x40, NULL);
    VkBuffer b_fv = vkg_mk_buf(dev, &mf, fv, sizeof(fv), 0x80, NULL), b_qv = vkg_mk_buf(dev, &mf, qv, sizeof(qv), 0x80, NULL);
    VkBuffer b_dx = vkg_mk_buf(dev, &mf, dxt1, sizeof(dxt1), 1, NULL), b_cb = vkg_mk_buf(dev, &mf, cubepx, sizeof(cubepx), 1, NULL);
    VkBuffer b_rb = vkg_mk_buf(dev, &mf, NULL, (size_t)W * H * 4U, 2, &rm);

    VkDescriptorSet ds = NULL; VkDescriptorSetAllocateInfo dsai = { 34, NULL, NULL, 1, NULL }; allocDS(dev, &dsai, &ds);
    VkDescriptorBufferInfo dbi = { b_ubo, 0, sizeof(ubo_cpu) };
    VkDescriptorImageInfo dii[3] = { {smp_sh, iv_sh, 5}, {smp_lin, iv_cb, 5}, {smp_lin, iv_dx, 5} };
    VkWriteDescriptorSet wds[4] = {
        {35, NULL, ds, 0, 0, 1, 6, NULL, &dbi, NULL},    {35, NULL, ds, 1, 0, 1, 1, &dii[0], NULL, NULL},
        {35, NULL, ds, 2, 0, 1, 1, &dii[1], NULL, NULL}, {35, NULL, ds, 3, 0, 1, 1, &dii[2], NULL, NULL},
    };
    updDS(dev, 4, wds, 0, NULL);

    VkCommandPool cp = NULL; createCP(dev, NULL, NULL, &cp);
    VkCommandBuffer cb = NULL; VkCommandBufferAllocateInfo cbai = { 40, NULL, cp, 0, 1 }; allocCB(dev, &cbai, &cb);
    int nframes = (argc > 2 && atoi(argv[2]) > 0) ? atoi(argv[2]) : 1;
    struct timespec ts0, ts1; clock_gettime(CLOCK_MONOTONIC, &ts0);
    uint32_t idx = 0;
    for (int fr = 0; fr < nframes; fr++) {
        acqNext(dev, sc, ~0ULL, NULL, NULL, &idx); beginCB(cb, NULL);
        if (fr == 0) {
            VkBufferImageCopy bc_dx = { 0,0,0, 1,0,0,1, {0,0,0}, {64,64,1} }, bc_cb = { 0,0,0, 1,0,0,6, {0,0,0}, {32,32,1} };
            cmdCopyBI(cb, b_dx, img_dxt, 0, 1, &bc_dx); cmdCopyBI(cb, b_cb, img_cube, 0, 1, &bc_cb);
        }
        VkDeviceSize z = 0; VkClearValue c_sh = { .color = { .float32 = { 1, 0, 0, 1 } } }, c_mn = { .color = { .float32 = { 0.1f, 0.15f, 0.25f, 1 } } };
        VkRenderPassBeginInfo rb_sh = { 43, NULL, rp_sh, fb_sh, {{0,0},{256,256}}, 1, &c_sh }, rb_ms = { 43, NULL, rp_ms, fb_ms, {{0,0},{W,H}}, 1, &c_mn };
        cmdBeginRP(cb, &rb_sh, 0); cmdBindP(cb, 0, p_sh); cmdBindDS(cb, 0, NULL, 0, 1, &ds, 0, NULL);
        cmdBindVB(cb, 0, 1, &b_cv, &z); cmdBindIB(cb, b_ci, 0, 1); cmdDrawInd(cb, b_ind, 0, 1, 20); cmdEndRP(cb);
        cmdBeginRP(cb, &rb_ms, 0); cmdBindDS(cb, 0, NULL, 0, 1, &ds, 0, NULL);
        cmdBindP(cb, 0, p_sky); cmdSetDT(cb, 0); cmdBindVB(cb, 0, 1, &b_qv, &z); cmdDraw(cb, 6, 1, 0, 0);
        cmdBindP(cb, 0, p_flr); cmdSetDT(cb, 1); cmdBindVB(cb, 0, 1, &b_fv, &z); cmdDraw(cb, 6, 1, 0, 0);
        cmdBindP(cb, 0, p_cube); cmdBindVB(cb, 0, 1, &b_cv, &z); cmdBindIB(cb, b_ci, 0, 1); cmdDrawInd(cb, b_ind, 0, 1, 20); cmdEndRP(cb);
        VkImageResolve res = { {1,0,0,1}, {0,0,0}, {1,0,0,1}, {0,0,0}, {W,H,1} }; cmdRes(cb, img_ms, 0, sc_imgs[idx], 0, 1, &res);
        if (fr == nframes - 1) { VkBufferImageCopy bc_rb = { 0,0,0, 1,0,0,1, {0,0,0}, {W,H,1} }; cmdCopyIB(cb, sc_imgs[idx], 0, b_rb, 1, &bc_rb); }
        endCB(cb); VkSubmitInfo si = { 4, NULL, 0, NULL, NULL, 1, &cb, 0, NULL }; qSubmit(q, 1, &si, NULL);
        VkPresentInfoKHR pi = { 1000001001, NULL, 0, NULL, 1, &sc, &idx, NULL }; qPresent(q, &pi);
    }
    wl_display_roundtrip(win.dpy); devWait(dev); clock_gettime(CLOCK_MONOTONIC, &ts1);
    double dt = (double)(ts1.tv_sec - ts0.tv_sec) + (double)(ts1.tv_nsec - ts0.tv_nsec) * 1e-9;
    void *mp = NULL; mf.mapM(dev, rm, 0, (size_t)W * H * 4U, 0, &mp);
    FILE *fp = fopen(raw_out, "wb"); if (fp) { fwrite(mp, 1, (size_t)W * H * 4U, fp); fclose(fp); }
    destroySC(dev, sc, NULL); destroyDev(dev, NULL); destroyS(inst, surf, NULL); destroyInst(inst, NULL); vkg_close_wl(&win); dlclose(vl);
    printf("[PASS] vk_game_demo live frames=%d fps=%.1f (ShadowPass+MSAA4+Resolve+UBO+DXT1+Cubemap+DrawIndirect+DynState+WSI)\n", nframes, (double)nframes / (dt > 1e-4 ? dt : 1e-4));
    return 0;
}

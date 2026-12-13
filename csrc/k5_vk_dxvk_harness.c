/* k5_vk_dxvk_harness.c - Unmodified DXVK-Grade Vulkan 1.1+ Multi-Pass Harness (0 libfermi!) */
#define _POSIX_C_SOURCE 200809L
#include "vk_fermi_game_abi.h"
#include "vk_game_demo_mesh.h"
#include "vk_game_demo_spv.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define LDI(g, i, n) (void *)(g)(i, #n)
#define LDD(g, d, n) (void *)(g)(d, #n)
typedef struct { uint32_t binding, ae, cnt, ty; size_t off, stride; } dut_e_t;
typedef struct { int32_t s; const void *p; uint32_t f, n; const dut_e_t *e; uint32_t ty; void *dsl; } dut_ci_t;
typedef struct { int32_t s; const void *p; uint32_t f, qt, qc, st; } qp_ci_t;
typedef struct { int32_t s; const void *p; uint32_t f; size_t sz; const void *d; } pc_ci_t;
typedef struct { int32_t s; const void *p; VkDeviceMemory m; uint32_t ht; } gfd_i_t;
static size_t _spv_skin_cs(uint32_t *w) {
    size_t n = 0; _hdr(w, &n, 5); O6(16, 2, 17, 64, 1, 1);
    O4(71, 10, 33, 0); O4(71, 11, 33, 1); O4(43, 3, 20, _f2u(1.0f));
    O4(59, 6, 10, 12); O4(59, 6, 11, 12); O4(59, 6, 12, 9);
    O4(61, 3, 30, 10); O4(61, 3, 31, 12); O5(133, 3, 32, 30, 31); O5(129, 3, 33, 32, 20);
    O3(62, 11, 33); _op(w, &n, 56, 1); return n;
}
static double _now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(int argc, char **argv) {
    (void)vkg_spv_sky_vp; (void)vkg_spv_sky_fp; (void)vkg_spv_floor_vp; const uint32_t W = 512, H = 512;
    vkg_wl_t win; if (vkg_open_wl(&win) != 0) return 1;
    void *vl = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL); if (!vl) return 1;
    PFN_vkVoidFunction (*gipa)(VkInstance, const char *) = dlsym(vl, "vkGetInstanceProcAddr");
    VkResult (*enumIE)(const char *, uint32_t *, VkExtensionProperties *) = LDI(gipa, NULL, vkEnumerateInstanceExtensionProperties);
    VkResult (*createInst)(const void *, const void *, VkInstance *) = LDI(gipa, NULL, vkCreateInstance);
    uint32_t nie = 0; enumIE(NULL, &nie, NULL); const char *iexts[2] = { "VK_KHR_surface", "VK_KHR_wayland_surface" };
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
    for (uint32_t i = 0; i < npd; i++) { VkPhysicalDeviceProperties pr; getProps(pds[i], &pr); if (pr.vendorID == 0x10DE && pr.deviceID == 0x0DEF) { pd = pds[i]; break; } }
    if (!pd) return 2;
    VkExtensionProperties dex[32]; uint32_t nde = 32; enumDE(pd, NULL, &nde, dex);
    uint32_t tot_ext = nie + nde; int has_dut = 0, has_ef = 0, has_pd = 0;
    for (uint32_t i = 0; i < nde; i++) {
        if (!strcmp(dex[i].extensionName, "VK_KHR_descriptor_update_template")) has_dut = 1;
        if (!strcmp(dex[i].extensionName, "VK_KHR_external_memory_fd")) has_ef = 1;
        if (!strcmp(dex[i].extensionName, "VK_KHR_push_descriptor")) has_pd = 1;
    }
    if (tot_ext < 18U || !has_dut || !has_ef || !has_pd) return 3;
    VkNativeSurfaceCreateInfoKHR sci = { 1000006000, NULL, 0, win.dpy, (uintptr_t)win.surf };
    VkSurfaceKHR surf = NULL; createWlS(inst, &sci, NULL, &surf);
    float qprio = 1.0f; struct { int32_t s; const void *n; uint32_t f, qf, qc; const float *p; } qci = { 2, NULL, 0, 0, 1, &qprio };
    const char *de_req[6] = { "VK_KHR_swapchain", "VK_KHR_maintenance1", "VK_KHR_descriptor_update_template", "VK_KHR_push_descriptor", "VK_KHR_external_memory_fd", "VK_EXT_extended_dynamic_state" };
    struct { int32_t s; const void *n; uint32_t f, qcc; const void *qcs; uint32_t lc; const char *const *ln; uint32_t ec; const char *const *en; const void *ef; } dci = { 3, NULL, 0, 1, &qci, 0, NULL, 6, de_req, NULL };
    VkDevice dev = NULL; createDev(pd, &dci, NULL, &dev);
    vkg_mem_fn_t mf = { LDD(gdpa, dev, vkCreateBuffer), LDD(gdpa, dev, vkGetBufferMemoryRequirements), LDD(gdpa, dev, vkAllocateMemory),
                        LDD(gdpa, dev, vkBindBufferMemory), LDD(gdpa, dev, vkMapMemory), LDD(gdpa, dev, vkUnmapMemory) };
    void (*getQ)(VkDevice, uint32_t, uint32_t, VkQueue *) = LDD(gdpa, dev, vkGetDeviceQueue);
    VkResult (*createSC)(VkDevice, const VkSwapchainCreateInfoKHR *, const void *, VkSwapchainKHR *) = LDD(gdpa, dev, vkCreateSwapchainKHR);
    void (*destroySC)(VkDevice, VkSwapchainKHR, const void *) = LDD(gdpa, dev, vkDestroySwapchainKHR);
    VkResult (*getSCImgs)(VkDevice, VkSwapchainKHR, uint32_t *, VkImage *) = LDD(gdpa, dev, vkGetSwapchainImagesKHR);
    VkResult (*acqImg)(VkDevice, VkSwapchainKHR, uint64_t, VkSemaphore, VkFence, uint32_t *) = LDD(gdpa, dev, vkAcquireNextImageKHR);
    VkResult (*present)(VkQueue, const VkPresentInfoKHR *) = LDD(gdpa, dev, vkQueuePresentKHR);
    VkResult (*createImg)(VkDevice, const VkImageCreateInfo *, const void *, VkImage *) = LDD(gdpa, dev, vkCreateImage);
    void (*getImgReq)(VkDevice, VkImage, VkMemoryRequirements *) = LDD(gdpa, dev, vkGetImageMemoryRequirements);
    VkResult (*bindImg)(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize) = LDD(gdpa, dev, vkBindImageMemory);
    VkResult (*createIV)(VkDevice, const VkImageViewCreateInfo *, const void *, VkImageView *) = LDD(gdpa, dev, vkCreateImageView);
    VkResult (*createRP)(VkDevice, const VkRenderPassCreateInfo *, const void *, VkRenderPass *) = LDD(gdpa, dev, vkCreateRenderPass);
    VkResult (*createFB)(VkDevice, const VkFramebufferCreateInfo *, const void *, VkFramebuffer *) = LDD(gdpa, dev, vkCreateFramebuffer);
    VkResult (*createSM)(VkDevice, const VkShaderModuleCreateInfo *, const void *, VkShaderModule *) = LDD(gdpa, dev, vkCreateShaderModule);
    VkResult (*createPC)(VkDevice, const pc_ci_t *, const void *, VkPipelineCache *) = LDD(gdpa, dev, vkCreatePipelineCache);
    VkResult (*getPCD)(VkDevice, VkPipelineCache, size_t *, void *) = LDD(gdpa, dev, vkGetPipelineCacheData);
    VkResult (*mergePC)(VkDevice, VkPipelineCache, uint32_t, const VkPipelineCache *) = LDD(gdpa, dev, vkMergePipelineCaches);
    VkResult (*createCP)(VkDevice, VkPipelineCache, uint32_t, const VkComputePipelineCreateInfo *, const void *, VkPipeline *) = LDD(gdpa, dev, vkCreateComputePipelines);
    VkResult (*createGP)(VkDevice, VkPipelineCache, uint32_t, const VkGraphicsPipelineCreateInfo *, const void *, VkPipeline *) = LDD(gdpa, dev, vkCreateGraphicsPipelines);
    VkResult (*allocDS)(VkDevice, const VkDescriptorSetAllocateInfo *, VkDescriptorSet *) = LDD(gdpa, dev, vkAllocateDescriptorSets);
    VkResult (*createDUT)(VkDevice, const dut_ci_t *, const void *, void **) = LDD(gdpa, dev, vkCreateDescriptorUpdateTemplateKHR);
    void (*updDUT)(VkDevice, VkDescriptorSet, void *, const void *) = LDD(gdpa, dev, vkUpdateDescriptorSetWithTemplateKHR);
    VkResult (*createQP)(VkDevice, const qp_ci_t *, const void *, void **) = LDD(gdpa, dev, vkCreateQueryPool);
    VkResult (*getQPR)(VkDevice, void *, uint32_t, uint32_t, size_t, void *, VkDeviceSize, VkFlags) = LDD(gdpa, dev, vkGetQueryPoolResults);
    VkResult (*createFn)(VkDevice, const void *, const void *, VkFence *) = LDD(gdpa, dev, vkCreateFence);
    VkResult (*waitFn)(VkDevice, uint32_t, const VkFence *, VkBool32, uint64_t) = LDD(gdpa, dev, vkWaitForFences);
    VkResult (*resetFn)(VkDevice, uint32_t, const VkFence *) = LDD(gdpa, dev, vkResetFences);
    VkResult (*getFd)(VkDevice, const gfd_i_t *, int *) = LDD(gdpa, dev, vkGetMemoryFdKHR);
    VkResult (*allocCB)(VkDevice, const VkCommandBufferAllocateInfo *, VkCommandBuffer *) = LDD(gdpa, dev, vkAllocateCommandBuffers);
    VkResult (*beginCB)(VkCommandBuffer, const void *) = LDD(gdpa, dev, vkBeginCommandBuffer);
    VkResult (*endCB)(VkCommandBuffer) = LDD(gdpa, dev, vkEndCommandBuffer);
    void (*cmdBP)(VkCommandBuffer, uint32_t, VkPipeline) = LDD(gdpa, dev, vkCmdBindPipeline);
    void (*cmdBDS)(VkCommandBuffer, uint32_t, VkPipelineLayout, uint32_t, uint32_t, const VkDescriptorSet *, uint32_t, const uint32_t *) = LDD(gdpa, dev, vkCmdBindDescriptorSets);
    void (*cmdPC)(VkCommandBuffer, VkPipelineLayout, VkFlags, uint32_t, uint32_t, const void *) = LDD(gdpa, dev, vkCmdPushConstants);
    void (*cmdDisp)(VkCommandBuffer, uint32_t, uint32_t, uint32_t) = LDD(gdpa, dev, vkCmdDispatch);
    void (*cmdDispInd)(VkCommandBuffer, VkBuffer, VkDeviceSize) = LDD(gdpa, dev, vkCmdDispatchIndirect);
    void (*cmdRQP)(VkCommandBuffer, void *, uint32_t, uint32_t) = LDD(gdpa, dev, vkCmdResetQueryPool);
    void (*cmdWTS)(VkCommandBuffer, VkFlags, void *, uint32_t) = LDD(gdpa, dev, vkCmdWriteTimestamp);
    void (*cmdBRP)(VkCommandBuffer, const VkRenderPassBeginInfo *, uint32_t) = LDD(gdpa, dev, vkCmdBeginRenderPass);
    void (*cmdERP)(VkCommandBuffer) = LDD(gdpa, dev, vkCmdEndRenderPass);
    void (*cmdBVB)(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer *, const VkDeviceSize *) = LDD(gdpa, dev, vkCmdBindVertexBuffers);
    void (*cmdBIB)(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t) = LDD(gdpa, dev, vkCmdBindIndexBuffer);
    void (*cmdDI)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, int32_t, uint32_t) = LDD(gdpa, dev, vkCmdDrawIndexed);
    void (*cmdCBI)(VkCommandBuffer, VkBuffer, VkImage, uint32_t, uint32_t, const VkBufferImageCopy *) = LDD(gdpa, dev, vkCmdCopyBufferToImage);
    void (*cmdRes)(VkCommandBuffer, VkImage, uint32_t, VkImage, uint32_t, uint32_t, const VkImageResolve *) = LDD(gdpa, dev, vkCmdResolveImage);
    void (*cmdBlit)(VkCommandBuffer, VkImage, uint32_t, VkImage, uint32_t, uint32_t, const VkImageBlit *, uint32_t) = LDD(gdpa, dev, vkCmdBlitImage);
    VkResult (*qSub)(VkQueue, uint32_t, const VkSubmitInfo *, VkFence) = LDD(gdpa, dev, vkQueueSubmit);
    VkQueue q = NULL; getQ(dev, 0, 0, &q);
    pc_ci_t pci = {17,NULL,0,0,NULL}; VkPipelineCache pc1 = NULL, pc2 = NULL; createPC(dev, &pci, NULL, &pc1);
    size_t pcsz = 0; getPCD(dev, pc1, &pcsz, NULL); uint8_t pcbin[64] = {0}; getPCD(dev, pc1, &pcsz, pcbin);
    pc_ci_t pci2 = {17,NULL,0,pcsz,pcbin}; createPC(dev, &pci2, NULL, &pc2); mergePC(dev, pc2, 1, &pc1);
    VkMemoryAllocateInfo gmai = {5,NULL,4096,1}; VkDeviceMemory gmem = NULL; mf.allocM(dev, &gmai, NULL, &gmem);
    gfd_i_t gfdi = {1000074002,NULL,gmem,1}; int dmabuf_fd = -1; getFd(dev, &gfdi, &dmabuf_fd);
    float sin_v[64], sout_v[64] = {0}; uint32_t ind_g[3] = {1,1,1};
    for (int i = 0; i < 64; i++) sin_v[i] = (float)(i + 1);
    VkDeviceMemory sm1=NULL, mm=NULL;
    VkBuffer sb0 = vkg_mk_buf(dev, &mf, sin_v, 256, 0x20, NULL), sb1 = vkg_mk_buf(dev, &mf, sout_v, 256, 0x20, &sm1), ib_ind = vkg_mk_buf(dev, &mf, ind_g, 16, 0x100, NULL);
    uint32_t spv[256]; size_t nw = _spv_skin_cs(spv);
    VkShaderModuleCreateInfo csmi = {16,NULL,0,nw*4U,spv}; VkShaderModule csm=NULL, svp=NULL, sfp=NULL, mvp=NULL, mfp=NULL;
    createSM(dev, &csmi, NULL, &csm);
    VkComputePipelineCreateInfo cpci = {29,NULL,0,{18,NULL,0,0x20,csm,"main",NULL},NULL,NULL,0};
    VkPipeline cpipe=NULL, p_sh=NULL, p_ms=NULL; createCP(dev, pc2, 1, &cpci, NULL, &cpipe);
    VkDescriptorSet ds_c=NULL, ds_g=NULL; VkDescriptorSetAllocateInfo dsai = {34,NULL,NULL,1,NULL};
    allocDS(dev, &dsai, &ds_c); allocDS(dev, &dsai, &ds_g);
    dut_e_t ce[2]={{0,0,1,7,0,0},{1,0,1,7,sizeof(VkDescriptorBufferInfo),0}}, ge[3]={{0,0,1,6,0,0},{1,0,1,1,sizeof(VkDescriptorBufferInfo),0},{3,0,1,1,sizeof(VkDescriptorBufferInfo)+sizeof(VkDescriptorImageInfo),0}};
    dut_ci_t cdci={1000085000,NULL,0,2,ce,0,NULL}, gdci={1000085000,NULL,0,3,ge,0,NULL};
    void *cdut=NULL, *gdut=NULL, *qp=NULL; createDUT(dev, &cdci, NULL, &cdut); createDUT(dev, &gdci, NULL, &gdut);
    VkDescriptorBufferInfo cbi[2]={{sb0,0,256},{sb1,0,256}}; updDUT(dev, ds_c, cdut, cbi);
    VkSwapchainCreateInfoKHR scci = {1000001000,NULL,0,surf,2,37,0,{W,H},1,0x10,0,0,NULL,1,1,0,1,NULL};
    VkSwapchainKHR sc = NULL; createSC(dev, &scci, NULL, &sc);
    VkImage sc_imgs[2]={0}, sh_im=NULL, hdr_ms=NULL, hdr_res=NULL, dxt_im=NULL; uint32_t nsc = 2; getSCImgs(dev, sc, &nsc, sc_imgs);
    VkImageCreateInfo ici_s={14,NULL,0,1,100,{256,256,1},1,1,1,0,0x14,0,0,NULL,0}, ici_h={14,NULL,0,1,97,{W,H,1},1,1,4,0,0x11,0,0,NULL,0},
                      ici_r={14,NULL,0,1,97,{W,H,1},1,1,1,0,0x13,0,0,NULL,0}, ici_d={14,NULL,0,1,131,{64,64,1},1,1,1,0,0x06,0,0,NULL,0};
    createImg(dev, &ici_s, NULL, &sh_im); createImg(dev, &ici_h, NULL, &hdr_ms); createImg(dev, &ici_r, NULL, &hdr_res); createImg(dev, &ici_d, NULL, &dxt_im);
    VkMemoryRequirements req; getImgReq(dev, hdr_res, &req); VkMemoryAllocateInfo mai = {5,NULL,req.size,0}; mf.allocM(dev, &mai, NULL, &mm); bindImg(dev, hdr_res, mm, 0);
    VkImageView sh_iv=NULL, ms_iv=NULL, dxt_iv=NULL;
    VkImageViewCreateInfo iv1={15,NULL,0,sh_im,1,100,{0},{0}}, iv2={15,NULL,0,hdr_ms,1,97,{0},{0}}, iv3={15,NULL,0,dxt_im,1,131,{0},{0}};
    createIV(dev, &iv1, NULL, &sh_iv); createIV(dev, &iv2, NULL, &ms_iv); createIV(dev, &iv3, NULL, &dxt_iv);
    VkAttachmentDescription a0={0,100,1,1,0,0,0,0,0}, a1={0,97,4,1,0,0,0,0,0};
    VkRenderPassCreateInfo rci0={38,NULL,0,1,&a0,0,NULL,0,NULL}, rci1={38,NULL,0,1,&a1,0,NULL,0,NULL};
    VkRenderPass rp_sh=NULL, rp_ms=NULL; createRP(dev, &rci0, NULL, &rp_sh); createRP(dev, &rci1, NULL, &rp_ms);
    VkFramebufferCreateInfo fci0={37,NULL,0,rp_sh,1,&sh_iv,256,256,1}, fci1={37,NULL,0,rp_ms,1,&ms_iv,W,H,1};
    VkFramebuffer fb_sh=NULL, fb_ms=NULL; createFB(dev, &fci0, NULL, &fb_sh); createFB(dev, &fci1, NULL, &fb_ms);
    vkg_vtx_t vb[24]; uint32_t ib[36]; vkg_build_cube(vb, ib);
    uint8_t dxt1[16*16*8], cube[6*32*32*4]; vkg_build_textures(dxt1, cube);
    float proj[16], view[16], mvp_m[16], lproj[16], lview[16], lmvp[16], ubo[56] = {0};
    const float eye[3]={3.9f,3.6f,4.4f}, tgt[3]={0,0.35f,0}, leye[3]={4.2f,6.2f,3.2f};
    vkg_persp(proj, 0.85f, 1.0f, 0.5f, 30.0f); vkg_lookat(view, eye, tgt); vkg_mul4(mvp_m, proj, view);
    vkg_persp(lproj, 1.05f, 1.0f, 1.5f, 18.0f); vkg_lookat(lview, leye, tgt); vkg_mul4(lmvp, lproj, lview);
    memcpy(ubo, mvp_m, 64); memcpy(ubo+16, lmvp, 64); memcpy(ubo+40, lmvp, 64);
    ubo[32]=0.45f; ubo[33]=0.78f; ubo[34]=0.42f; ubo[36]=1.0f; ubo[37]=0.95f; ubo[38]=0.88f;
    VkBuffer vbuf = vkg_mk_buf(dev, &mf, vb, sizeof(vb), 0x80, NULL), ibuf = vkg_mk_buf(dev, &mf, ib, sizeof(ib), 0x40, NULL),
             ubuf = vkg_mk_buf(dev, &mf, ubo, sizeof(ubo), 0x10, NULL), dbuf = vkg_mk_buf(dev, &mf, dxt1, sizeof(dxt1), 1, NULL);
    struct { VkDescriptorBufferInfo b; VkDescriptorImageInfo s; VkDescriptorImageInfo t; } gdata = {{ubuf,0,sizeof(ubo)},{NULL,sh_iv,5},{NULL,dxt_iv,5}};
    updDUT(dev, ds_g, gdut, &gdata);
    nw = vkg_spv_shadow_vp(spv, 0); csmi.codeSize=nw*4U; createSM(dev, &csmi, NULL, &svp);
    nw = vkg_spv_shadow_fp(spv); csmi.codeSize=nw*4U; createSM(dev, &csmi, NULL, &sfp);
    nw = vkg_spv_shadow_vp(spv, 1); csmi.codeSize=nw*4U; createSM(dev, &csmi, NULL, &mvp);
    nw = vkg_spv_cube_fp(spv, 0); csmi.codeSize=nw*4U; createSM(dev, &csmi, NULL, &mfp);
    VkPipelineShaderStageCreateInfo st0[2]={{18,NULL,0,1,svp,"main",NULL},{18,NULL,0,16,sfp,"main",NULL}}, st1[2]={{18,NULL,0,1,mvp,"main",NULL},{18,NULL,0,16,mfp,"main",NULL}};
    VkVertexInputBindingDescription vbd={0,sizeof(vkg_vtx_t),0};
    VkVertexInputAttributeDescription vad[3]={{0,0,106,0},{1,0,106,12},{3,0,103,24}};
    VkPipelineVertexInputStateCreateInfo vi={19,NULL,0,1,&vbd,3,vad}; VkPipelineMultisampleStateCreateInfo ms4={24,NULL,0,4,0,0,NULL,0,0};
    VkGraphicsPipelineCreateInfo gpi0={28,NULL,0,2,st0,&vi,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,rp_sh,0,NULL,0},
                                 gpi1={28,NULL,0,2,st1,&vi,NULL,NULL,NULL,NULL,&ms4,NULL,NULL,NULL,NULL,rp_ms,0,NULL,0};
    createGP(dev, pc2, 1, &gpi0, NULL, &p_sh); createGP(dev, pc2, 1, &gpi1, NULL, &p_ms);
    qp_ci_t qpci = {11,NULL,0,2,4,0}; createQP(dev, &qpci, NULL, &qp);
    VkFence fence = NULL; createFn(dev, NULL, NULL, &fence);
    VkCommandBuffer cb = NULL; VkCommandBufferAllocateInfo cbai = {40,NULL,NULL,0,1}; allocCB(dev, &cbai, &cb);
    VkDeviceSize zoff = 0; float scale = 2.5f; double t0 = _now();
    for (int f = 0; f < 60; f++) {
        uint32_t sidx = 0; acqImg(dev, sc, ~0ULL, NULL, NULL, &sidx); resetFn(dev, 1, &fence);
        beginCB(cb, NULL); cmdRQP(cb, qp, 0, 2); cmdWTS(cb, 1, qp, 0);
        if (f == 0) { VkBufferImageCopy bic = {0,0,0,1,0,0,1,{0,0,0},{64,64,1}}; cmdCBI(cb, dbuf, dxt_im, 7, 1, &bic); }
        cmdBP(cb, 1, cpipe); cmdBDS(cb, 1, NULL, 0, 1, &ds_c, 0, NULL); cmdPC(cb, NULL, 0x20, 0, 4, &scale);
        if (f == 0) cmdDispInd(cb, ib_ind, 0); else cmdDisp(cb, 1, 1, 1);
        VkClearValue c1={.color={{1,0,0,1}}}, c2={.color={{0.07f,0.12f,0.22f,1}}};
        VkRenderPassBeginInfo rb0={43,NULL,rp_sh,fb_sh,{{0,0},{256,256}},1,&c1}, rb1={43,NULL,rp_ms,fb_ms,{{0,0},{W,H}},1,&c2};
        cmdBRP(cb, &rb0, 0); cmdBP(cb, 0, p_sh); cmdBDS(cb, 0, NULL, 0, 1, &ds_g, 0, NULL);
        cmdBVB(cb, 0, 1, &vbuf, &zoff); cmdBIB(cb, ibuf, 0, 1); cmdDI(cb, 36, 9, 0, 0, 0); cmdERP(cb);
        cmdBRP(cb, &rb1, 0); cmdBP(cb, 0, p_ms); cmdBDS(cb, 0, NULL, 0, 1, &ds_g, 0, NULL);
        cmdDI(cb, 36, 9, 0, 0, 0); cmdERP(cb);
        VkImageResolve rreg = {{1,0,0,1},{0,0,0},{1,0,0,1},{0,0,0},{W,H,1}}; cmdRes(cb, hdr_ms, 0, hdr_res, 0, 1, &rreg);
        VkImageBlit breg = {{1,0,0,1},{{0,0,0},{(int32_t)W,(int32_t)H,1}},{1,0,0,1},{{0,0,0},{(int32_t)W,(int32_t)H,1}}};
        cmdBlit(cb, hdr_res, 0, sc_imgs[sidx], 0, 1, &breg, 1); cmdWTS(cb, 2, qp, 1); endCB(cb);
        VkSubmitInfo si = {4,NULL,0,NULL,NULL,1,&cb,0,NULL}; qSub(q, 1, &si, fence); waitFn(dev, 1, &fence, 1, ~0ULL);
        VkPresentInfoKHR pi = {1000001001,NULL,0,NULL,1,&sc,&sidx,NULL}; present(q, &pi);
    }
    double fps = 60.0 / (_now() - t0); uint64_t ts[2] = {0}; getQPR(dev, qp, 0, 2, 16, ts, 8, 1);
    float *outp = NULL; mf.mapM(dev, sm1, 0, 256, 0, (void **)&outp); float sk0 = outp[0], sk7 = outp[7]; mf.unmapM(dev, sm1);
    if (argc > 1) { void *px = NULL; mf.mapM(dev, mm, 0, W*H*4U, 0, &px); FILE *fp = fopen(argv[1], "wb"); if (fp) { fwrite(px, 1, W*H*4U, fp); fclose(fp); } mf.unmapM(dev, mm); }
    printf("K5_DXVK_OK exts=%u (inst=%u dev=%u) fps=%.1f dt_ns=%llu skin0=%.2f skin7=%.2f pcache=%zu dmabuf_fd=%d\n", tot_ext, nie, nde, fps, (unsigned long long)(ts[1] > ts[0] ? ts[1] - ts[0] : 0), sk0, sk7, pcsz, dmabuf_fd);
    if (dmabuf_fd >= 0) { close(dmabuf_fd); }
    destroySC(dev, sc, NULL); destroyS(inst, surf, NULL); destroyInst(inst, NULL); vkg_close_wl(&win); dlclose(vl);
    return (fps >= 100.0 && sk0 > 3.4f && sk0 < 3.6f && sk7 > 20.9f && sk7 < 21.1f && ts[1] > ts[0]) ? 0 : 1;
}

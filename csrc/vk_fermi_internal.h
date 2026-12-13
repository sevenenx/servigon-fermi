/* vk_fermi_internal.h - Internal Handles, Shaders, Game/DXVK State, WSI & Command Ops */
#ifndef VK_FERMI_INTERNAL_H
#define VK_FERMI_INTERNAL_H

#include "fermi_adv.h"
#include "fermi_sc.h"
#include "vk_fermi_game_abi.h"

#define VK_MAX_CMDS  256
#define VK_MAX_BINDS 8

struct VkInstance_T       { uintptr_t loader_magic; VkPhysicalDevice phys; };
struct VkPhysicalDevice_T { uintptr_t loader_magic; VkInstance inst; };
struct VkQueue_T          { uintptr_t loader_magic; VkDevice dev; };

struct VkDevice_T {
    uintptr_t        loader_magic;
    fermi_ctx_t     *gpu;
    VkQueue          queue;
    fermi_3d_state_t st3d;
    int              st3d_ready;
    uint32_t         default_tex;
    char             shader_dir[256];
};

struct VkDeviceMemory_T {
    uint64_t        gpu_va;
    size_t          size;
    void           *mapped;
    VkDevice        dev;
    int             is_gtt;
    fermi_gtt_buf_t gtt;
};
struct VkBuffer_T       { size_t size; uint64_t gpu_va; VkDeviceMemory mem; size_t mem_off; };

struct VkSampler_T {
    uint32_t mag_filter, min_filter, mip_mode, addr_u, addr_v, cmp_en, cmp_op;
};

struct VkImage_T {
    uint32_t width, height, format, mip_levels, layers, samples, flags, usage;
    uint64_t gpu_va, bl_va;
    VkDeviceMemory mem;
    uint32_t tile_mode, tic_slot;
    int      has_tic, is_r32f, is_cube;
};

struct VkImageView_T    { VkImage img; uint32_t view_type, format; };
struct VkRenderPass_T   { int is_shadow_rp, msaa4; };
struct VkFramebuffer_T  { uint32_t width, height; VkImage color_img, depth_img; int is_shadow_fb, msaa4; };
struct VkPipelineLayout_T { uint32_t dummy; };
struct VkDescriptorSetLayout_T { uint32_t dummy; };
struct VkDescriptorPool_T { uint32_t dummy; };
struct VkCommandPool_T  { uint32_t dummy; };
struct VkFence_T        { uint32_t signaled; };

struct VkShaderModule_T {
    uint32_t stage, local_x, local_y, local_z, code_off, gpr;
    int      compiled;
};

struct VkDescriptorSet_T {
    uint64_t    buf_va[VK_MAX_BINDS];
    size_t      buf_sz[VK_MAX_BINDS];
    uint64_t    ubo_va[4];
    uint32_t    ubo_sz[4];
    VkImageView img_view[VK_MAX_BINDS];
    VkSampler   sampler[VK_MAX_BINDS];
    int         has_ubo, has_img;
};

struct VkPipeline_T {
    int      is_compute, has_custom_gfx, has_vtx_fmt, msaa4, is_adv;
    uint32_t code_off, gpr, vp_off, vp_gpr, fp_off, fp_gpr;
    uint32_t local_x, local_y, local_z;
    uint32_t v_stride, vtx_fmt[4], flags, depth_func;
};

enum {
    VK_OP_BIND_PIPE = 1, VK_OP_BIND_DS, VK_OP_PUSH_CONST, VK_OP_DISPATCH,
    VK_OP_BEGIN_RP, VK_OP_BIND_VB, VK_OP_BIND_IB, VK_OP_DRAW, VK_OP_DRAW_IDX,
    VK_OP_END_RP, VK_OP_COPY_IMG_BUF, VK_OP_COPY_BUF, VK_OP_COPY_BUF_IMG,
    VK_OP_DRAW_IDX_INDIRECT, VK_OP_RESOLVE_IMG, VK_OP_BLIT_IMG,
    VK_OP_SET_CULL, VK_OP_SET_DEPTH_TEST, VK_OP_SET_DEPTH_WRITE, VK_OP_SET_DEPTH_OP,
    VK_OP_DISPATCH_IND, VK_OP_WRITE_TS, VK_OP_RESET_QP
};

typedef struct {
    uint32_t op, u0, u1, u2, u3;
    uint64_t ptr0, ptr1;
    uint8_t  data[192];
} vk_rec_cmd_t;

struct VkCommandBuffer_T {
    uintptr_t    loader_magic;
    VkDevice     dev;
    vk_rec_cmd_t cmds[VK_MAX_CMDS];
    uint32_t     n_cmds;
};

VkResult VKAPI_CALL vk_fermi_AllocMem(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *);
void     VKAPI_CALL vk_fermi_FreeMem(VkDevice, VkDeviceMemory, const void *);
VkResult VKAPI_CALL vk_fermi_MapMem(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void **);
void     VKAPI_CALL vk_fermi_UnmapMem(VkDevice, VkDeviceMemory);
VkResult VKAPI_CALL vk_fermi_CreateBuf(VkDevice, const VkBufferCreateInfo *, const void *, VkBuffer *);
void     VKAPI_CALL vk_fermi_DestroyBuf(VkDevice, VkBuffer, const void *);
void     VKAPI_CALL vk_fermi_GetBufReq(VkDevice, VkBuffer, VkMemoryRequirements *);
VkResult VKAPI_CALL vk_fermi_BindBuf(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
VkResult VKAPI_CALL vk_fermi_CreateImg(VkDevice, const VkImageCreateInfo *, const void *, VkImage *);
void     VKAPI_CALL vk_fermi_DestroyImg(VkDevice, VkImage, const void *);
void     VKAPI_CALL vk_fermi_GetImgReq(VkDevice, VkImage, VkMemoryRequirements *);
VkResult VKAPI_CALL vk_fermi_BindImg(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize);
VkResult VKAPI_CALL vk_fermi_CreateImgView(VkDevice, const VkImageViewCreateInfo *, const void *, VkImageView *);
void     VKAPI_CALL vk_fermi_DestroyImgView(VkDevice, VkImageView, const void *);
VkResult VKAPI_CALL vk_fermi_CreateShader(VkDevice, const VkShaderModuleCreateInfo *, const void *, VkShaderModule *);
void     VKAPI_CALL vk_fermi_DestroyShader(VkDevice, VkShaderModule, const void *);
VkResult VKAPI_CALL vk_fermi_CreateStubObj(VkDevice, const void *, const void *, void **);
void     VKAPI_CALL vk_fermi_DestroyStubObj(VkDevice, void *, const void *);
VkResult VKAPI_CALL vk_fermi_CreateFB(VkDevice, const VkFramebufferCreateInfo *, const void *, VkFramebuffer *);
VkResult VKAPI_CALL vk_fermi_AllocDS(VkDevice, const VkDescriptorSetAllocateInfo *, VkDescriptorSet *);
void     VKAPI_CALL vk_fermi_UpdateDS(VkDevice, uint32_t, const VkWriteDescriptorSet *, uint32_t, const void *);
VkResult VKAPI_CALL vk_fermi_CreateCompPipe(VkDevice, VkPipelineCache, uint32_t, const VkComputePipelineCreateInfo *, const void *, VkPipeline *);
VkResult VKAPI_CALL vk_fermi_CreateGfxPipe(VkDevice, VkPipelineCache, uint32_t, const VkGraphicsPipelineCreateInfo *, const void *, VkPipeline *);
VkResult VKAPI_CALL vk_fermi_WaitFences(VkDevice, uint32_t, const VkFence *, VkBool32, uint64_t);
VkResult VKAPI_CALL vk_fermi_ResetFences(VkDevice, uint32_t, const VkFence *);

/* Game/DXVK layer (vk_fermi_game.c) */
int      vk_fermi_ensure_3d(VkDevice dev, uint32_t w, uint32_t h);
VkResult VKAPI_CALL vk_fermi_CreateSampler(VkDevice, const VkSamplerCreateInfo *, const void *, VkSampler *);
VkResult VKAPI_CALL vk_fermi_CreateRP(VkDevice, const VkRenderPassCreateInfo *, const void *, VkRenderPass *);
void     vk_fermi_parse_gfx_pipe(VkPipeline p, const VkGraphicsPipelineCreateInfo *ci);
int      vk_fermi_upload_buf_img(VkDevice dev, uint64_t src_va, VkImage im, uint32_t w, uint32_t h);
int      vk_fermi_exec_resolve(VkDevice dev, VkImage src, VkImage dst, uint32_t w, uint32_t h);
int      vk_fermi_exec_blit(VkDevice dev, VkImage src, VkImage dst, uint32_t w, uint32_t h);
int      vk_fermi_exec_adv_rp(VkDevice dev, VkFramebuffer fb, const float clr[4], const fermi_adv_draw_t *ds, uint32_t cnt);
void     vk_fermi_fill_adv_draw(VkDevice dev, fermi_adv_draw_t *ad, VkPipeline p, VkDescriptorSet ds,
                                const uint32_t *pc, uint64_t vb, uint32_t vsz, uint64_t ib, uint32_t isz,
                                uint32_t icnt, uint32_t fidx, uint32_t inst, uint32_t fvtx, uint32_t vcnt,
                                uint32_t dflags, uint32_t dcmp);
PFN_vkVoidFunction vk_fermi_lookup_device(const char *name);
PFN_vkVoidFunction vk_fermi_lookup_game_dev(const char *name);
PFN_vkVoidFunction vk_fermi_lookup_dxvk_dev(const char *name);
PFN_vkVoidFunction vk_fermi_lookup_wsi_inst(const char *name);
PFN_vkVoidFunction vk_fermi_lookup_wsi_dev(const char *name);
VkResult vk_fermi_enum_inst_ext(uint32_t *cnt, VkExtensionProperties *p);
VkResult vk_fermi_enum_dev_ext(uint32_t *cnt, VkExtensionProperties *p);
void     vk_fermi_exec_write_ts(VkDevice dev, void *qp, uint32_t qidx);
void     vk_fermi_exec_reset_qp(void *qp, uint32_t first, uint32_t cnt);

#endif

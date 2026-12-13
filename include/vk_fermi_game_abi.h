/* vk_fermi_game_abi.h - Exact LP64 Khronos Vulkan 1.1+ Game/DXVK Extension Structs */
#ifndef VK_FERMI_GAME_ABI_H
#define VK_FERMI_GAME_ABI_H

#include "vk_fermi_wsi_abi.h"

typedef struct {
    int32_t     sType;
    const void *pNext;
    VkFlags     flags;
    uint32_t    magFilter, minFilter, mipmapMode;
    uint32_t    addressModeU, addressModeV, addressModeW;
    float       mipLodBias;
    VkBool32    anisotropyEnable;
    float       maxAnisotropy;
    VkBool32    compareEnable;
    uint32_t    compareOp;
    float       minLod, maxLod;
    uint32_t    borderColor;
    VkBool32    unnormalizedCoordinates;
} VkSamplerCreateInfo;

typedef struct { uint32_t binding, stride, inputRate; } VkVertexInputBindingDescription;
typedef struct { uint32_t location, binding, format, offset; } VkVertexInputAttributeDescription;

typedef struct {
    int32_t                                  sType;
    const void                              *pNext;
    VkFlags                                  flags;
    uint32_t                                 vertexBindingDescriptionCount;
    const VkVertexInputBindingDescription   *pVertexBindingDescriptions;
    uint32_t                                 vertexAttributeDescriptionCount;
    const VkVertexInputAttributeDescription *pVertexAttributeDescriptions;
} VkPipelineVertexInputStateCreateInfo;

typedef struct {
    int32_t     sType;
    const void *pNext;
    VkFlags     flags;
    VkBool32    depthClampEnable, rasterizerDiscardEnable;
    uint32_t    polygonMode;
    VkFlags     cullMode;
    uint32_t    frontFace;
    VkBool32    depthBiasEnable;
    float       depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor, lineWidth;
} VkPipelineRasterizationStateCreateInfo;

typedef struct {
    uint32_t failOp, passOp, depthFailOp, compareOp, compareMask, writeMask, reference;
} VkStencilOpState;

typedef struct {
    int32_t          sType;
    const void      *pNext;
    VkFlags          flags;
    VkBool32         depthTestEnable, depthWriteEnable;
    uint32_t         depthCompareOp;
    VkBool32         depthBoundsTestEnable, stencilTestEnable;
    VkStencilOpState front, back;
    float            minDepthBounds, maxDepthBounds;
} VkPipelineDepthStencilStateCreateInfo;

typedef struct {
    VkBool32 blendEnable;
    uint32_t srcColorBlendFactor, dstColorBlendFactor, colorBlendOp;
    uint32_t srcAlphaBlendFactor, dstAlphaBlendFactor, alphaBlendOp;
    VkFlags  colorWriteMask;
} VkPipelineColorBlendAttachmentState;

typedef struct {
    int32_t                                    sType;
    const void                                *pNext;
    VkFlags                                    flags;
    VkBool32                                   logicOpEnable;
    uint32_t                                   logicOp, attachmentCount;
    const VkPipelineColorBlendAttachmentState *pAttachments;
    float                                      blendConstants[4];
} VkPipelineColorBlendStateCreateInfo;

typedef struct {
    int32_t         sType;
    const void     *pNext;
    VkFlags         flags;
    uint32_t        rasterizationSamples;
    VkBool32        sampleShadingEnable;
    float           minSampleShading;
    const uint32_t *pSampleMask;
    VkBool32        alphaToCoverageEnable, alphaToOneEnable;
} VkPipelineMultisampleStateCreateInfo;

typedef struct { float x, y, width, height, minDepth, maxDepth; } VkViewport;

typedef struct {
    VkFlags  aspectMask;
    uint32_t mipLevel, baseArrayLayer, layerCount;
} VkImageSubresourceLayers;

typedef struct {
    VkImageSubresourceLayers srcSubresource;
    VkOffset3D               srcOffsets[2];
    VkImageSubresourceLayers dstSubresource;
    VkOffset3D               dstOffsets[2];
} VkImageBlit;

typedef struct {
    VkImageSubresourceLayers srcSubresource;
    VkOffset3D               srcOffset;
    VkImageSubresourceLayers dstSubresource;
    VkOffset3D               dstOffset;
    VkExtent3D               extent;
} VkImageResolve;

typedef struct {
    uint32_t indexCount, instanceCount, firstIndex;
    int32_t  vertexOffset;
    uint32_t firstInstance;
} VkDrawIndexedIndirectCommand;

typedef struct {
    VkFlags  flags;
    uint32_t format, samples, loadOp, storeOp, stencilLoadOp, stencilStoreOp;
    uint32_t initialLayout, finalLayout;
} VkAttachmentDescription;

typedef struct {
    int32_t                        sType;
    const void                    *pNext;
    VkFlags                        flags;
    uint32_t                       attachmentCount;
    const VkAttachmentDescription *pAttachments;
    uint32_t                       subpassCount;
    const void                    *pSubpasses;
    uint32_t                       dependencyCount;
    const void                    *pDependencies;
} VkRenderPassCreateInfo;

#endif

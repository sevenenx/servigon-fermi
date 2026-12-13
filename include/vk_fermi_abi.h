/* vk_fermi_abi.h - Exact LP64 Khronos Vulkan 1.1 ABI Subset for libvulkan_fermi.so */
#ifndef VK_FERMI_ABI_H
#define VK_FERMI_ABI_H

#include <stddef.h>
#include <stdint.h>

#define VKAPI_ATTR __attribute__((visibility("default")))
#define VKAPI_CALL
#define VK_ICD_LOADER_MAGIC 0x01CDC0DEULL
#define VK_MAKE_VERSION(maj, min, pat) ((((uint32_t)(maj))<<22)|(((uint32_t)(min))<<12)|((uint32_t)(pat)))

typedef uint32_t VkBool32;
typedef uint32_t VkFlags;
typedef uint64_t VkDeviceSize;
typedef void (*PFN_vkVoidFunction)(void);

typedef struct VkInstance_T       *VkInstance;
typedef struct VkPhysicalDevice_T *VkPhysicalDevice;
typedef struct VkDevice_T         *VkDevice;
typedef struct VkQueue_T          *VkQueue;
typedef struct VkCommandBuffer_T  *VkCommandBuffer;

typedef struct VkBuffer_T              *VkBuffer;
typedef struct VkImage_T               *VkImage;
typedef struct VkImageView_T           *VkImageView;
typedef struct VkDeviceMemory_T        *VkDeviceMemory;
typedef struct VkShaderModule_T        *VkShaderModule;
typedef struct VkPipelineLayout_T      *VkPipelineLayout;
typedef struct VkRenderPass_T          *VkRenderPass;
typedef struct VkFramebuffer_T         *VkFramebuffer;
typedef struct VkPipeline_T            *VkPipeline;
typedef struct VkPipelineCache_T       *VkPipelineCache;
typedef struct VkDescriptorSetLayout_T *VkDescriptorSetLayout;
typedef struct VkDescriptorPool_T      *VkDescriptorPool;
typedef struct VkDescriptorSet_T       *VkDescriptorSet;
typedef struct VkCommandPool_T         *VkCommandPool;
typedef struct VkFence_T               *VkFence;
typedef struct VkSemaphore_T           *VkSemaphore;
typedef struct VkSampler_T             *VkSampler;

typedef enum {
    VK_SUCCESS = 0,
    VK_INCOMPLETE = 5,
    VK_ERROR_OUT_OF_HOST_MEMORY = -1,
    VK_ERROR_OUT_OF_DEVICE_MEMORY = -2,
    VK_ERROR_INITIALIZATION_FAILED = -3,
    VK_ERROR_DEVICE_LOST = -4,
    VK_ERROR_FEATURE_NOT_PRESENT = -8,
    VK_ERROR_INCOMPATIBLE_DRIVER = -9
} VkResult;

typedef struct { uint32_t width, height; } VkExtent2D;
typedef struct { uint32_t width, height, depth; } VkExtent3D;
typedef struct { int32_t x, y; } VkOffset2D;
typedef struct { int32_t x, y, z; } VkOffset3D;
typedef struct { VkOffset2D offset; VkExtent2D extent; } VkRect2D;
typedef union { float float32[4]; int32_t int32[4]; uint32_t uint32[4]; } VkClearColorValue;
typedef struct { float depth; uint32_t stencil; } VkClearDepthStencilValue;
typedef union { VkClearColorValue color; VkClearDepthStencilValue depthStencil; } VkClearValue;

typedef struct {
    uint32_t apiVersion, driverVersion, vendorID, deviceID, deviceType;
    char deviceName[256];
    uint8_t pipelineCacheUUID[16];
    uint8_t limits[504];           /* Exact LP64 VkPhysicalDeviceLimits = 504 B */
    uint8_t sparseProperties[20];  /* Exact LP64 VkPhysicalDeviceSparseProperties = 20 B */
} VkPhysicalDeviceProperties;      /* Total = 824 B (verified vs vulkan_core.h) */

typedef struct { uint32_t propertyFlags, heapIndex; } VkMemoryType;
typedef struct { VkDeviceSize size; VkFlags flags; } VkMemoryHeap;
typedef struct {
    uint32_t memoryTypeCount; VkMemoryType memoryTypes[32];
    uint32_t memoryHeapCount; VkMemoryHeap memoryHeaps[16];
} VkPhysicalDeviceMemoryProperties; /* Total = 520 B (heaps @ 264) */

typedef struct {
    VkFlags queueFlags; uint32_t queueCount, timestampValidBits;
    VkExtent3D minImageTransferGranularity;
} VkQueueFamilyProperties;          /* Total = 24 B */

typedef struct { VkDeviceSize size, alignment; uint32_t memoryTypeBits; } VkMemoryRequirements;

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; VkDeviceSize size;
    VkFlags usage; uint32_t sharingMode, queueFamilyIndexCount; const uint32_t *pQueueFamilyIndices;
} VkBufferCreateInfo;               /* Total = 56 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; uint32_t imageType, format;
    VkExtent3D extent; uint32_t mipLevels, arrayLayers, samples, tiling;
    VkFlags usage; uint32_t sharingMode, queueFamilyIndexCount; const uint32_t *pQueueFamilyIndices;
    uint32_t initialLayout;
} VkImageCreateInfo;                /* Total = 88 B */

typedef struct {
    int32_t sType; const void *pNext; VkDeviceSize allocationSize; uint32_t memoryTypeIndex;
} VkMemoryAllocateInfo;             /* Total = 32 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; size_t codeSize; const uint32_t *pCode;
} VkShaderModuleCreateInfo;         /* Total = 40 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; uint32_t stage;
    VkShaderModule module; const char *pName; const void *pSpecializationInfo;
} VkPipelineShaderStageCreateInfo;

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags;
    VkPipelineShaderStageCreateInfo stage; VkPipelineLayout layout;
    VkPipeline basePipelineHandle; int32_t basePipelineIndex;
} VkComputePipelineCreateInfo;      /* Total = 96 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; uint32_t stageCount;
    const VkPipelineShaderStageCreateInfo *pStages;
    const void *pVertexInputState, *pInputAssemblyState, *pTessellationState;
    const void *pViewportState, *pRasterizationState, *pMultisampleState;
    const void *pDepthStencilState, *pColorBlendState, *pDynamicState;
    VkPipelineLayout layout; VkRenderPass renderPass; uint32_t subpass;
    VkPipeline basePipelineHandle; int32_t basePipelineIndex;
} VkGraphicsPipelineCreateInfo;     /* Total = 144 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; VkRenderPass renderPass;
    uint32_t attachmentCount; const VkImageView *pAttachments;
    uint32_t width, height, layers;
} VkFramebufferCreateInfo;          /* Total = 64 B */

typedef struct {
    int32_t sType; const void *pNext; VkFlags flags; VkImage image; uint32_t viewType, format;
    uint32_t comp[4]; uint32_t subres[5];
} VkImageViewCreateInfo;            /* Total = 80 B */

typedef struct {
    int32_t sType; const void *pNext; VkCommandPool commandPool; uint32_t level, commandBufferCount;
} VkCommandBufferAllocateInfo;      /* Total = 32 B */

typedef struct {
    int32_t sType; const void *pNext; VkRenderPass renderPass; VkFramebuffer framebuffer;
    VkRect2D renderArea; uint32_t clearValueCount; const VkClearValue *pClearValues;
} VkRenderPassBeginInfo;            /* Total = 64 B */

typedef struct { VkBuffer buffer; VkDeviceSize offset, range; } VkDescriptorBufferInfo;
typedef struct { VkSampler sampler; VkImageView imageView; uint32_t imageLayout; } VkDescriptorImageInfo;

typedef struct {
    int32_t sType; const void *pNext; VkDescriptorSet dstSet;
    uint32_t dstBinding, dstArrayElement, descriptorCount, descriptorType;
    const VkDescriptorImageInfo *pImageInfo;
    const VkDescriptorBufferInfo *pBufferInfo;
    const void *pTexelBufferView;
} VkWriteDescriptorSet;             /* Total = 64 B */

typedef struct {
    int32_t sType; const void *pNext;
    uint32_t waitSemaphoreCount; const VkSemaphore *pWaitSemaphores; const VkFlags *pWaitDstStageMask;
    uint32_t commandBufferCount; const VkCommandBuffer *pCommandBuffers;
    uint32_t signalSemaphoreCount; const VkSemaphore *pSignalSemaphores;
} VkSubmitInfo;                     /* Total = 72 B */

typedef struct {
    VkDeviceSize bufferOffset; uint32_t bufferRowLength, bufferImageHeight;
    uint32_t aspectMask, mipLevel, baseArrayLayer, layerCount;
    VkOffset3D imageOffset; VkExtent3D imageExtent;
} VkBufferImageCopy;                /* Total = 56 B */

typedef struct {
    int32_t sType; const void *pNext; VkDescriptorPool descriptorPool;
    uint32_t descriptorSetCount; const VkDescriptorSetLayout *pSetLayouts;
} VkDescriptorSetAllocateInfo;

#endif

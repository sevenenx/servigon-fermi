/* vk_demo_loader.h - Dynamic loader for real system Khronos libvulkan.so.1 */
#ifndef VK_DEMO_LOADER_H
#define VK_DEMO_LOADER_H

#include "vk_fermi_abi.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

#define VK_CHK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) { \
    fprintf(stderr, "VK FAIL %d @ %d\n", _r, __LINE__); exit(1); } } while (0)

typedef struct {
    VkResult (*vkCreateInstance)(const void*, const void*, VkInstance*);
    void     (*vkDestroyInstance)(VkInstance, const void*);
    VkResult (*vkEnumeratePhysicalDevices)(VkInstance, uint32_t*, VkPhysicalDevice*);
    void     (*vkGetPhysicalDeviceProperties)(VkPhysicalDevice, VkPhysicalDeviceProperties*);
    void     (*vkGetPhysicalDeviceMemoryProperties)(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties*);
    VkResult (*vkCreateDevice)(VkPhysicalDevice, const void*, const void*, VkDevice*);
    void     (*vkDestroyDevice)(VkDevice, const void*);
    void     (*vkGetDeviceQueue)(VkDevice, uint32_t, uint32_t, VkQueue*);
    VkResult (*vkAllocateMemory)(VkDevice, const VkMemoryAllocateInfo*, const void*, VkDeviceMemory*);
    void     (*vkFreeMemory)(VkDevice, VkDeviceMemory, const void*);
    VkResult (*vkMapMemory)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void**);
    void     (*vkUnmapMemory)(VkDevice, VkDeviceMemory);
    VkResult (*vkCreateBuffer)(VkDevice, const VkBufferCreateInfo*, const void*, VkBuffer*);
    void     (*vkGetBufferMemoryRequirements)(VkDevice, VkBuffer, VkMemoryRequirements*);
    VkResult (*vkBindBufferMemory)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
    VkResult (*vkCreateImage)(VkDevice, const VkImageCreateInfo*, const void*, VkImage*);
    void     (*vkGetImageMemoryRequirements)(VkDevice, VkImage, VkMemoryRequirements*);
    VkResult (*vkBindImageMemory)(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize);
    VkResult (*vkCreateImageView)(VkDevice, const VkImageViewCreateInfo*, const void*, VkImageView*);
    VkResult (*vkCreateShaderModule)(VkDevice, const VkShaderModuleCreateInfo*, const void*, VkShaderModule*);
    VkResult (*vkCreateDescriptorSetLayout)(VkDevice, const void*, const void*, VkDescriptorSetLayout*);
    VkResult (*vkCreateDescriptorPool)(VkDevice, const void*, const void*, VkDescriptorPool*);
    VkResult (*vkAllocateDescriptorSets)(VkDevice, const VkDescriptorSetAllocateInfo*, VkDescriptorSet*);
    void     (*vkUpdateDescriptorSets)(VkDevice, uint32_t, const VkWriteDescriptorSet*, uint32_t, const void*);
    VkResult (*vkCreatePipelineLayout)(VkDevice, const void*, const void*, VkPipelineLayout*);
    VkResult (*vkCreateRenderPass)(VkDevice, const void*, const void*, VkRenderPass*);
    VkResult (*vkCreateFramebuffer)(VkDevice, const VkFramebufferCreateInfo*, const void*, VkFramebuffer*);
    VkResult (*vkCreateComputePipelines)(VkDevice, VkPipelineCache, uint32_t, const VkComputePipelineCreateInfo*, const void*, VkPipeline*);
    VkResult (*vkCreateGraphicsPipelines)(VkDevice, VkPipelineCache, uint32_t, const VkGraphicsPipelineCreateInfo*, const void*, VkPipeline*);
    VkResult (*vkCreateCommandPool)(VkDevice, const void*, const void*, VkCommandPool*);
    VkResult (*vkAllocateCommandBuffers)(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer*);
    VkResult (*vkBeginCommandBuffer)(VkCommandBuffer, const void*);
    VkResult (*vkEndCommandBuffer)(VkCommandBuffer);
    void     (*vkCmdBindPipeline)(VkCommandBuffer, uint32_t, VkPipeline);
    void     (*vkCmdBindDescriptorSets)(VkCommandBuffer, uint32_t, VkPipelineLayout, uint32_t, uint32_t, const VkDescriptorSet*, uint32_t, const uint32_t*);
    void     (*vkCmdPushConstants)(VkCommandBuffer, VkPipelineLayout, VkFlags, uint32_t, uint32_t, const void*);
    void     (*vkCmdDispatch)(VkCommandBuffer, uint32_t, uint32_t, uint32_t);
    void     (*vkCmdBeginRenderPass)(VkCommandBuffer, const VkRenderPassBeginInfo*, uint32_t);
    void     (*vkCmdEndRenderPass)(VkCommandBuffer);
    void     (*vkCmdBindVertexBuffers)(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer*, const VkDeviceSize*);
    void     (*vkCmdBindIndexBuffer)(VkCommandBuffer, VkBuffer, VkDeviceSize, uint32_t);
    void     (*vkCmdDrawIndexed)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, int32_t, uint32_t);
    void     (*vkCmdCopyImageToBuffer)(VkCommandBuffer, VkImage, uint32_t, VkBuffer, uint32_t, const VkBufferImageCopy*);
    VkResult (*vkQueueSubmit)(VkQueue, uint32_t, const VkSubmitInfo*, VkFence);
    VkResult (*vkQueueWaitIdle)(VkQueue);
} VkDemoFns;

#define VDL(lib, f, sym) do { *(void **)&(f)->sym = dlsym((lib), #sym); \
    if (!(f)->sym) { fprintf(stderr, "missing %s\n", #sym); return -1; } } while (0)

static inline int vk_demo_load(void *lib, VkDemoFns *f) {
    VDL(lib, f, vkCreateInstance); VDL(lib, f, vkDestroyInstance);
    VDL(lib, f, vkEnumeratePhysicalDevices); VDL(lib, f, vkGetPhysicalDeviceProperties);
    VDL(lib, f, vkGetPhysicalDeviceMemoryProperties);
    VDL(lib, f, vkCreateDevice); VDL(lib, f, vkDestroyDevice); VDL(lib, f, vkGetDeviceQueue);
    VDL(lib, f, vkAllocateMemory); VDL(lib, f, vkFreeMemory);
    VDL(lib, f, vkMapMemory); VDL(lib, f, vkUnmapMemory);
    VDL(lib, f, vkCreateBuffer); VDL(lib, f, vkGetBufferMemoryRequirements); VDL(lib, f, vkBindBufferMemory);
    VDL(lib, f, vkCreateImage); VDL(lib, f, vkGetImageMemoryRequirements); VDL(lib, f, vkBindImageMemory);
    VDL(lib, f, vkCreateImageView); VDL(lib, f, vkCreateShaderModule);
    VDL(lib, f, vkCreateDescriptorSetLayout); VDL(lib, f, vkCreateDescriptorPool);
    VDL(lib, f, vkAllocateDescriptorSets); VDL(lib, f, vkUpdateDescriptorSets);
    VDL(lib, f, vkCreatePipelineLayout); VDL(lib, f, vkCreateRenderPass); VDL(lib, f, vkCreateFramebuffer);
    VDL(lib, f, vkCreateComputePipelines); VDL(lib, f, vkCreateGraphicsPipelines);
    VDL(lib, f, vkCreateCommandPool); VDL(lib, f, vkAllocateCommandBuffers);
    VDL(lib, f, vkBeginCommandBuffer); VDL(lib, f, vkEndCommandBuffer);
    VDL(lib, f, vkCmdBindPipeline); VDL(lib, f, vkCmdBindDescriptorSets);
    VDL(lib, f, vkCmdPushConstants); VDL(lib, f, vkCmdDispatch);
    VDL(lib, f, vkCmdBeginRenderPass); VDL(lib, f, vkCmdEndRenderPass);
    VDL(lib, f, vkCmdBindVertexBuffers); VDL(lib, f, vkCmdBindIndexBuffer);
    VDL(lib, f, vkCmdDrawIndexed); VDL(lib, f, vkCmdCopyImageToBuffer);
    VDL(lib, f, vkQueueSubmit); VDL(lib, f, vkQueueWaitIdle);
    return 0;
}

#endif

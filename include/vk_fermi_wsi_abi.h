/* vk_fermi_wsi_abi.h - Exact LP64 Khronos Vulkan WSI Extension Structs */
#ifndef VK_FERMI_WSI_ABI_H
#define VK_FERMI_WSI_ABI_H

#include "vk_fermi_abi.h"

#define VK_ICD_WSI_PLATFORM_WAYLAND 1U
#define VK_ICD_WSI_PLATFORM_XLIB    4U

typedef struct VkSurfaceKHR_T   *VkSurfaceKHR;
typedef struct VkSwapchainKHR_T *VkSwapchainKHR;

typedef struct {
    char     extensionName[256];
    uint32_t specVersion;
} VkExtensionProperties;

typedef struct {
    VkDeviceSize srcOffset, dstOffset, size;
} VkBufferCopy;

typedef struct {
    uint32_t   minImageCount, maxImageCount;
    VkExtent2D currentExtent, minImageExtent, maxImageExtent;
    uint32_t   maxImageArrayLayers;
    VkFlags    supportedTransforms, currentTransform, supportedCompositeAlpha, supportedUsageFlags;
} VkSurfaceCapabilitiesKHR;

typedef struct {
    uint32_t format;
    uint32_t colorSpace;
} VkSurfaceFormatKHR;

typedef struct {
    int32_t     sType;
    const void *pNext;
    VkFlags     flags;
    void       *display; /* struct wl_display* or Display* */
    uintptr_t   handle;  /* struct wl_surface* or X11 Window */
} VkNativeSurfaceCreateInfoKHR;

typedef struct {
    int32_t        sType;
    const void    *pNext;
    VkFlags        flags;
    VkSurfaceKHR   surface;
    uint32_t       minImageCount;
    uint32_t       imageFormat;
    uint32_t       imageColorSpace;
    VkExtent2D     imageExtent;
    uint32_t       imageArrayLayers;
    VkFlags        imageUsage;
    uint32_t       imageSharingMode;
    uint32_t       queueFamilyIndexCount;
    const uint32_t *pQueueFamilyIndices;
    uint32_t       preTransform;
    uint32_t       compositeAlpha;
    uint32_t       presentMode;
    uint32_t       clipped;
    VkSwapchainKHR oldSwapchain;
} VkSwapchainCreateInfoKHR;

typedef struct {
    int32_t               sType;
    const void           *pNext;
    uint32_t              waitSemaphoreCount;
    const VkSemaphore    *pWaitSemaphores;
    uint32_t              swapchainCount;
    const VkSwapchainKHR *pSwapchains;
    const uint32_t       *pImageIndices;
    VkResult             *pResults;
} VkPresentInfoKHR;

/* Matches Khronos vk_icd.h VkIcdSurfaceWayland / VkIcdSurfaceXlib layout! */
typedef struct {
    uint32_t  platform; /* 1=Wayland, 4=Xlib (LP64: 4B pad before dpy) */
    void     *dpy;
    uintptr_t handle;
} vk_icd_surface_t;

#endif

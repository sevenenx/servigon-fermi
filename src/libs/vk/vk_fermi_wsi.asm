; =============================================================================
; vk_fermi_wsi.asm - Real Vulkan WSI (Wayland wl_shm + Xlib XShm Swapchain)
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn calloc
extrn free
extrn strcmp
extrn memfd_create
extrn ftruncate
extrn mmap
extrn munmap
extrn close
extrn shmget
extrn shmat
extrn shmctl
extrn shmdt
extrn fermi_alloc
extrn fermi_free
extrn fermi_adv_detile_rt
extrn fermi_prime_init
extrn fermi_prime_fini
extrn fermi_prime_present_xrgb
extrn fermi_prime_present_tiled_xrgb
extrn wl_shm_interface
extrn wl_registry_interface
extrn wl_shm_pool_interface
extrn wl_buffer_interface
extrn wl_proxy_get_version
extrn wl_proxy_marshal_flags
extrn wl_proxy_add_listener
extrn wl_proxy_destroy
extrn wl_display_roundtrip
extrn wl_display_flush
extrn XCreateGC
extrn XFreeGC
extrn XSetErrorHandler
extrn XSync
extrn XFlush
extrn XShmQueryExtension
extrn XShmCreateImage
extrn XShmAttach
extrn XShmDetach
extrn XShmPutImage

section '.bss' writeable align 4
plobj g_vk_xshm_err
    rd 1
pendobj g_vk_xshm_err

section '.rodata' align 8
plobj k_memfd_nm
    db 'vk_fermi_sc', 0
pendobj k_memfd_nm

macro wsi_str lbl, txt
    plobj lbl
        db txt, 0
    pendobj lbl
end macro

wsi_str kw_cwl, 'vkCreateWaylandSurfaceKHR'
wsi_str kw_cxl, 'vkCreateXlibSurfaceKHR'
wsi_str kw_cxc, 'vkCreateXcbSurfaceKHR'
wsi_str kw_pxc, 'vkGetPhysicalDeviceXcbPresentationSupportKHR'
wsi_str kw_ds, 'vkDestroySurfaceKHR'
wsi_str kw_ss, 'vkGetPhysicalDeviceSurfaceSupportKHR'
wsi_str kw_sc, 'vkGetPhysicalDeviceSurfaceCapabilitiesKHR'
wsi_str kw_sf, 'vkGetPhysicalDeviceSurfaceFormatsKHR'
wsi_str kw_sm, 'vkGetPhysicalDeviceSurfacePresentModesKHR'
wsi_str kw_pwl, 'vkGetPhysicalDeviceWaylandPresentationSupportKHR'
wsi_str kw_pxl, 'vkGetPhysicalDeviceXlibPresentationSupportKHR'
wsi_str kw_csc, 'vkCreateSwapchainKHR'
wsi_str kw_dsc, 'vkDestroySwapchainKHR'
wsi_str kw_gsci, 'vkGetSwapchainImagesKHR'
wsi_str kw_ani, 'vkAcquireNextImageKHR'
wsi_str kw_qp, 'vkQueuePresentKHR'

section '.data.rel.ro' writeable align 8
plobj g_wsi_inst_tbl
    dq kw_cwl, vk_create_wl_surf
    dq kw_cxl, vk_create_xlib_surf
    dq kw_cxc, vk_create_xcb_surf
    dq kw_pxc, vk_xlib_pres_sup
    dq kw_ds, vk_destroy_surf
    dq kw_ss, vk_surf_support
    dq kw_sc, vk_surf_caps
    dq kw_sf, vk_surf_formats
    dq kw_sm, vk_surf_modes
    dq kw_pwl, vk_wl_pres_sup
    dq kw_pxl, vk_xlib_pres_sup
    dq 0, 0
pendobj g_wsi_inst_tbl

plobj g_wsi_dev_tbl
    dq kw_csc, vk_create_sc
    dq kw_dsc, vk_destroy_sc
    dq kw_gsci, vk_get_sc_imgs
    dq kw_ani, vk_acquire_next
    dq kw_qp, vk_queue_present
    dq 0, 0
pendobj g_wsi_dev_tbl

include 'vk_fermi_wsi_p2.inc'
include 'vk_fermi_wsi_p3.inc'
include 'vk_fermi_wsi_p4.inc'
pic_noexec_stack

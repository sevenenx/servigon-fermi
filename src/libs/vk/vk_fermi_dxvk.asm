; =============================================================================
; vk_fermi_dxvk.asm - DXVK/Proton Vulkan 1.1+ Extensions, Templates & Queries
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn calloc
extrn memcpy
extrn strcmp
extrn dup
extrn clock_gettime
extrn fermi_sync
extrn vk_fermi_UpdateDS
extrn vk_fermi_GetBufReq
extrn vk_fermi_GetImgReq
extrn vk_fermi_BindBuf
extrn vk_fermi_BindImg
extrn vk_fermi_DestroyStubObj

macro vk_ext name, ver
    local s
s:  db name, 0
    times (256 - ($ - s)) db 0
    dd ver
end macro

section '.rodata' align 8
plobj g_inst_exts
    vk_ext 'VK_KHR_surface', 25
    vk_ext 'VK_KHR_wayland_surface', 6
    vk_ext 'VK_KHR_xlib_surface', 6
    vk_ext 'VK_KHR_xcb_surface', 6
    vk_ext 'VK_KHR_get_physical_device_properties2', 2
    vk_ext 'VK_KHR_external_memory_capabilities', 1
pendobj g_inst_exts

plobj g_dev_exts
    vk_ext 'VK_KHR_swapchain', 70
    vk_ext 'VK_KHR_maintenance1', 2
    vk_ext 'VK_KHR_maintenance2', 1
    vk_ext 'VK_KHR_maintenance3', 1
    vk_ext 'VK_KHR_descriptor_update_template', 1
    vk_ext 'VK_KHR_push_descriptor', 2
    vk_ext 'VK_KHR_dedicated_allocation', 3
    vk_ext 'VK_KHR_get_memory_requirements2', 1
    vk_ext 'VK_KHR_bind_memory2', 1
    vk_ext 'VK_KHR_image_format_list', 1
    vk_ext 'VK_KHR_external_memory', 1
    vk_ext 'VK_KHR_external_memory_fd', 1
    vk_ext 'VK_EXT_external_memory_dma_buf', 1
    vk_ext 'VK_EXT_vertex_attribute_divisor', 3
    vk_ext 'VK_EXT_extended_dynamic_state', 1
    vk_ext 'VK_EXT_transform_feedback', 1
pendobj g_dev_exts

plobj k_pc_uuid
    db 'FERMI_SM21_V40__'
pendobj k_pc_uuid

plobj ks_cdut
    db 'vkCreateDescriptorUpdateTemplate', 0
pendobj ks_cdut
plobj ks_cdutk
    db 'vkCreateDescriptorUpdateTemplateKHR', 0
pendobj ks_cdutk
plobj ks_ddut
    db 'vkDestroyDescriptorUpdateTemplate', 0
pendobj ks_ddut
plobj ks_ddutk
    db 'vkDestroyDescriptorUpdateTemplateKHR', 0
pendobj ks_ddutk
plobj ks_uds
    db 'vkUpdateDescriptorSetWithTemplate', 0
pendobj ks_uds
plobj ks_udsk
    db 'vkUpdateDescriptorSetWithTemplateKHR', 0
pendobj ks_udsk
plobj ks_cqp
    db 'vkCreateQueryPool', 0
pendobj ks_cqp
plobj ks_dqp
    db 'vkDestroyQueryPool', 0
pendobj ks_dqp
plobj ks_gqpr
    db 'vkGetQueryPoolResults', 0
pendobj ks_gqpr
plobj ks_cpc
    db 'vkCreatePipelineCache', 0
pendobj ks_cpc
plobj ks_dpc
    db 'vkDestroyPipelineCache', 0
pendobj ks_dpc
plobj ks_gpcd
    db 'vkGetPipelineCacheData', 0
pendobj ks_gpcd
plobj ks_mpc
    db 'vkMergePipelineCaches', 0
pendobj ks_mpc
plobj ks_gbmr2
    db 'vkGetBufferMemoryRequirements2', 0
pendobj ks_gbmr2
plobj ks_gbmr2k
    db 'vkGetBufferMemoryRequirements2KHR', 0
pendobj ks_gbmr2k
plobj ks_gimr2
    db 'vkGetImageMemoryRequirements2', 0
pendobj ks_gimr2
plobj ks_gimr2k
    db 'vkGetImageMemoryRequirements2KHR', 0
pendobj ks_gimr2k
plobj ks_bbm2
    db 'vkBindBufferMemory2', 0
pendobj ks_bbm2
plobj ks_bbm2k
    db 'vkBindBufferMemory2KHR', 0
pendobj ks_bbm2k
plobj ks_bim2
    db 'vkBindImageMemory2', 0
pendobj ks_bim2
plobj ks_bim2k
    db 'vkBindImageMemory2KHR', 0
pendobj ks_bim2k
plobj ks_gmfd
    db 'vkGetMemoryFdKHR', 0
pendobj ks_gmfd
plobj ks_gfs
    db 'vkGetFenceStatus', 0
pendobj ks_gfs
plobj ks_cpds
    db 'vkCmdPushDescriptorSetKHR', 0
pendobj ks_cpds

section '.data.rel.ro' writeable align 8
plobj g_dxvk_tbl
    dq ks_cdut, vk_create_dut
    dq ks_cdutk, vk_create_dut
    dq ks_ddut, vk_fermi_DestroyStubObj
    dq ks_ddutk, vk_fermi_DestroyStubObj
    dq ks_uds, vk_update_ds_tmpl
    dq ks_udsk, vk_update_ds_tmpl
    dq ks_cqp, vk_create_qp
    dq ks_dqp, vk_fermi_DestroyStubObj
    dq ks_gqpr, vk_get_qp_res
    dq ks_cpc, vk_create_pc
    dq ks_dpc, vk_fermi_DestroyStubObj
    dq ks_gpcd, vk_get_pc_data
    dq ks_mpc, vk_merge_pc
    dq ks_gbmr2, vk_get_bmr2
    dq ks_gbmr2k, vk_get_bmr2
    dq ks_gimr2, vk_get_imr2
    dq ks_gimr2k, vk_get_imr2
    dq ks_bbm2, vk_bind_bm2
    dq ks_bbm2k, vk_bind_bm2
    dq ks_bim2, vk_bind_im2
    dq ks_bim2k, vk_bind_im2
    dq ks_gmfd, vk_get_mem_fd
    dq ks_gfs, vk_get_fence_st
    dq ks_cpds, vk_cmd_push_ds
    dq 0, 0
pendobj g_dxvk_tbl

include 'vk_fermi_dxvk_p2.inc'
include 'vk_fermi_dxvk_p3.inc'
pic_noexec_stack

; =============================================================================
; vk_fermi_core.asm - Khronos Vulkan 1.1+ WSI ICD Entry Points, Instance & Dev
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn calloc
extrn free
extrn getenv
extrn snprintf
extrn strcmp
extrn access
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_bl_reset
extrn vk_fermi_enum_inst_ext
extrn vk_fermi_enum_dev_ext
extrn vk_fermi_lookup_device
extrn vk_fermi_lookup_wsi_inst

macro core_str lbl, txt
    plobj lbl
        db txt, 0
    pendobj lbl
end macro

section '.rodata' align 8
core_str k_dev_name, 'Fermi-Servigon GF108M (NVS 5400M)'
plobj k_uuid
    db 'FERMI_SM21_V40__'
pendobj k_uuid
core_str k_fermi0, '/dev/fermi0'
core_str k_env_sock, 'FERMI_SOCK'
core_str k_def_sock, '/tmp/fermi_drv.sock'
core_str k_env_sdir, 'FERMI_SHADER_DIR'
core_str k_def_sdir, FERMI_DEFAULT_DIST_DIR
core_str k_fmt_s, '%s'

core_str ks_gdpa, 'vkGetDeviceProcAddr'
core_str ks_ddev, 'vkDestroyDevice'
core_str ks_gdq, 'vkGetDeviceQueue'
core_str ks_gipa, 'vkGetInstanceProcAddr'
core_str ks_eiv, 'vkEnumerateInstanceVersion'
core_str ks_eie, 'vkEnumerateInstanceExtensionProperties'
core_str ks_ci, 'vkCreateInstance'
core_str ks_di, 'vkDestroyInstance'
core_str ks_epd, 'vkEnumeratePhysicalDevices'
core_str ks_gpp, 'vkGetPhysicalDeviceProperties'
core_str ks_gpp2, 'vkGetPhysicalDeviceProperties2'
core_str ks_gpf, 'vkGetPhysicalDeviceFeatures'
core_str ks_gpf2, 'vkGetPhysicalDeviceFeatures2'
core_str ks_gpfmt, 'vkGetPhysicalDeviceFormatProperties'
core_str ks_gpifmt, 'vkGetPhysicalDeviceImageFormatProperties'
core_str ks_gpsparse, 'vkGetPhysicalDeviceSparseImageFormatProperties'
core_str ks_gpmp, 'vkGetPhysicalDeviceMemoryProperties'
core_str ks_gpmp2, 'vkGetPhysicalDeviceMemoryProperties2'
core_str ks_gqfp, 'vkGetPhysicalDeviceQueueFamilyProperties'
core_str ks_gqfp2, 'vkGetPhysicalDeviceQueueFamilyProperties2'
core_str ks_ede, 'vkEnumerateDeviceExtensionProperties'
core_str ks_edl, 'vkEnumerateDeviceLayerProperties'
core_str ks_cd, 'vkCreateDevice'

section '.data.rel.ro' writeable align 8
plobj g_inst_tbl
    dq ks_gipa, vk_icdGetInstanceProcAddr
    dq ks_eiv, vk_enum_inst_ver
    dq ks_eie, vk_enum_inst_ext
    dq ks_ci, vk_create_inst
    dq ks_di, vk_destroy_inst
    dq ks_epd, vk_enum_phys_devs
    dq ks_gpp, vk_get_phys_props
    dq ks_gpp2, vk_get_phys_props2
    dq ks_gpf, vk_get_phys_feats
    dq ks_gpf2, vk_get_phys_feats2
    dq ks_gpfmt, vk_get_phys_fmt_props
    dq ks_gpifmt, vk_get_phys_img_fmt_props
    dq ks_gpsparse, vk_get_phys_sparse_props
    dq ks_gpmp, vk_get_phys_mem_props
    dq ks_gpmp2, vk_get_phys_mem_props2
    dq ks_gqfp, vk_get_qfam_props
    dq ks_gqfp2, vk_get_qfam_props2
    dq ks_ede, vk_enum_dev_ext
    dq ks_edl, vk_enum_zero
    dq ks_cd, vk_create_dev
    dq 0, 0
pendobj g_inst_tbl

section '.text' executable align 16

plfunc vk_enum_inst_ver
    test rdi, rdi
    jz .ok
    mov dword [rdi], VK_API_VER_1_1
.ok:
    xor eax, eax
    pret
pendfunc vk_enum_inst_ver

plfunc vk_enum_inst_ext
    mov rdi, rsi
    mov rsi, rdx
    call PLT.vk_fermi_enum_inst_ext
    pret
pendfunc vk_enum_inst_ext

plfunc vk_create_inst
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r13, rdx                ; out
    mov edi, 1
    mov esi, SZ_VK_INST
    call PLT.calloc
    mov rbx, rax
    mov edi, 1
    mov esi, SZ_VK_PD
    call PLT.calloc
    mov r12, rax
    test rbx, rbx
    jz .oom
    test r12, r12
    jz .oom
    mov qword [rbx + VKI_MAGIC], VK_ICD_LOADER_MAGIC
    mov qword [r12 + VKPD_MAGIC], VK_ICD_LOADER_MAGIC
    mov [rbx + VKI_PHYS], r12
    mov [r12 + VKPD_INST], rbx
    mov [r13], rbx
    xor eax, eax
    jmp .ret
.oom:
    mov rdi, rbx
    call PLT.free
    mov rdi, r12
    call PLT.free
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_create_inst

include 'vk_fermi_core_p2.inc'
include 'vk_fermi_core_p3.inc'
include 'vk_fermi_core_p4.inc'
pic_noexec_stack
